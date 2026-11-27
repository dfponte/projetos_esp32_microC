/******************************************************************************
Modificado from espressif by: Danie F Ponte
Criando um segundo device no Rainmaker 

Ajuga: https://evaluation.rainmaker.espressif.com/en/get-started#introduction
Tipos padrão rmaker: https://docs.rainmaker.espressif.com/docs/dev/firmware/fw_usage_guides/custom-types-standard-types/

*******************************************************************************/

#include <string.h>                // Include standard library for string manipulation functions
#include <inttypes.h>              // Include standard library for integer type definitions (fixed-width integers)
#include <freertos/FreeRTOS.h>     // Include FreeRTOS library for real-time operating system functions
#include <freertos/task.h>         // Include FreeRTOS task management functions for multitasking
#include <esp_log.h>               // Include ESP logging library for debugging and logging purposes
#include <esp_event.h>             // Include ESP event library for handling and dispatching system events
#include <nvs_flash.h>             // Include NVS (Non-Volatile Storage) flash library for storing data in flash memory



#include <esp_rmaker_core.h>       // Include ESP RainMaker core library for connecting devices to RainMaker cloud
#include <esp_rmaker_standard_types.h> // Include standard types for ESP RainMaker devices
#include <esp_rmaker_standard_params.h> // Include standard parameters for ESP RainMaker devices (e.g., power, name)
#include <esp_rmaker_standard_devices.h> // Include standard devices (e.g., switch, light) for RainMaker
#include <esp_rmaker_schedule.h>   // Include RainMaker scheduling functionalities
#include <esp_rmaker_scenes.h>     // Include RainMaker scene management for device group control
#include <esp_rmaker_console.h>    // Include console features for ESP RainMaker for command-line interface (CLI)
#include <esp_rmaker_ota.h>        // Include Over-The-Air (OTA) update functionalities for RainMaker devices



#include <esp_rmaker_common_events.h> // Include common event definitions for ESP RainMaker

#include <app_network.h>           // Include custom application networking functionalities (e.g., Wi-Fi setup)
#include <app_insights.h>          // Include application insights for monitoring device metrics and analytics

#include "app_priv.h"              // Include application-specific private definitions and functions

static const char *TAG = "app_main"; // Define a logging tag to identify log messages related to this application's main functionality
#define OUTPUT_GPIO_RELAY1    2


/* Callback to handle commands received from the RainMaker cloud */
static esp_err_t write_cb(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
            const esp_rmaker_param_val_t val, void *priv_data, esp_rmaker_write_ctx_t *ctx)
{
    if (ctx) {
        ESP_LOGI(TAG, "Received write request via : %s", esp_rmaker_device_cb_src_to_str(ctx->src));
    }
    
    //update your device here
     if(app_driver_set_gpio(esp_rmaker_param_get_name(param),val.val.b)==ESP_OK){
       esp_rmaker_param_update(param,val);
     }

    return ESP_OK;
}




void app_main()
{
    /* Initialize Application specific hardware drivers and
     * set initial state.
     */
    app_driver_init();

    /* Initialize NVS. */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK( err );

    /* Initialize Wi-Fi. Note that, this should be called before esp_rmaker_node_init()
     */
    app_network_init();

    /* Register an event handler to catch RainMaker events */
    //Examples:
    ESP_ERROR_CHECK(esp_event_handler_register(RMAKER_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(RMAKER_COMMON_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(APP_NETWORK_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(RMAKER_OTA_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    

    /* Initialize the ESP RainMaker Agent.
 * This configures the RainMaker service for the device.
 * Note that this should be called after app_network_init() but before app_network_start()
 */
esp_rmaker_config_t rainmaker_cfg = {
    .enable_time_sync = false, // Disable automatic time synchronization (optional, can be enabled if needed)
};

// Initialize the RainMaker node with the specified configuration, device name, and device type (Change the device type according to your project)
esp_rmaker_node_t *node = esp_rmaker_node_init(&rainmaker_cfg, "Relay", "GPIO-Device");

esp_rmaker_scenes_enable();

if (!node) {
    // Log an error message and abort the program if the node could not be initialized
    ESP_LOGE(TAG, "Could not initialise node. Aborting!!!");
    vTaskDelay(5000 / portTICK_PERIOD_MS); // Delay for 5 seconds before aborting
    abort();  // Terminate the program if the node initialization fails
}

/* Create a device and add the relevant parameters to it */

//
//esp_rmaker_param_t *esp_rmaker_param_create(const char *param_name, const char *type,esp_rmaker_param_val_t val, uint8_t properties);

 esp_rmaker_device_t *gpio_device = esp_rmaker_device_create("Home Control", ESP_RMAKER_DEVICE_SWITCH, NULL);
 esp_rmaker_device_add_cb(gpio_device, write_cb, NULL);


 //Criar parâmetros para nosso dispositivo gpio_device 
  esp_rmaker_param_t *relay1_param = esp_rmaker_param_create("Relay1",NULL,esp_rmaker_bool(false),PROP_FLAG_READ | PROP_FLAG_WRITE);
  esp_rmaker_param_add_ui_type(relay1_param,ESP_RMAKER_UI_TOGGLE);   
  esp_rmaker_device_add_param(gpio_device,relay1_param);

// Step 1:
  //Criar parâmetros para nosso segundo dispositivo gpio_device 
  esp_rmaker_param_t *relay2_param = esp_rmaker_param_create("Relay2",NULL,esp_rmaker_bool(false),PROP_FLAG_READ | PROP_FLAG_WRITE);
  esp_rmaker_param_add_ui_type(relay2_param,ESP_RMAKER_UI_TOGGLE);   
  esp_rmaker_device_add_param(gpio_device,relay2_param);

  esp_rmaker_node_add_device(node,gpio_device);

    /* Enable OTA */
    esp_rmaker_ota_enable_default();

    /* Enable Insights. Requires CONFIG_ESP_INSIGHTS_ENABLED=y */
    app_insights_enable();

    /* Start the ESP RainMaker Agent */
    esp_rmaker_start();

    /* Start the Wi-Fi.
     * If the node is provisioned, it will start connection attempts,
     * else, it will start Wi-Fi provisioning. The function will return
     * after a connection has been successfully established
     */
    err = app_network_start(POP_TYPE_RANDOM);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Could not start Wifi. Aborting!!!");
        vTaskDelay(5000/portTICK_PERIOD_MS);
        abort();
    }
}

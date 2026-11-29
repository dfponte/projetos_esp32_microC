#include <string.h>
#include <inttypes.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_event.h>
#include <nvs_flash.h>

#include <esp_rmaker_core.h>
#include <esp_rmaker_standard_types.h>
#include <esp_rmaker_standard_params.h>
#include <esp_rmaker_standard_devices.h>
#include <esp_rmaker_schedule.h>
#include <esp_rmaker_scenes.h>
#include <esp_rmaker_console.h>
#include <esp_rmaker_ota.h>
#include <esp_rmaker_common_events.h>
#include <esp_rmaker_utils.h>


#include <app_network.h>
#include <app_insights.h>

#include "app_priv.h"

static const char *TAG = "app_main";

/* Callback para lidar com comandos recebidos da nuvem RainMaker */
static esp_err_t write_cb(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
                          const esp_rmaker_param_val_t val, void *priv_data, esp_rmaker_write_ctx_t *ctx)
{
    if (ctx) {
        ESP_LOGI(TAG, "Received write request via : %s", esp_rmaker_device_cb_src_to_str(ctx->src));
    }
    
    if (app_driver_set_gpio(esp_rmaker_device_get_name(device), val.val.b) == ESP_OK) {
        esp_rmaker_param_update_and_report(param, val);
    }

    return ESP_OK;
}

void app_main()
{
    /* Inicializa os drivers de hardware (GPIOs e botão) */
    app_driver_init();

    /* Inicializa o NVS */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* Inicializa o Wi-Fi */
    app_network_init();

    /* Inicializa o agente ESP RainMaker */
    esp_rmaker_config_t rainmaker_cfg = {
        .enable_time_sync = true,
    };
    esp_rmaker_node_t *node = esp_rmaker_node_init(&rainmaker_cfg, "ESP32-S3-Q1", "RELAY-Control");
   
    if (!node) {
        ESP_LOGE(TAG, "Could not initialise node. Aborting!!!");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        abort();
    }
    /* Configura o fuso horário automaticamente (Brasília / Fortaleza / Teresina: UTC-3) */
     esp_rmaker_time_set_timezone("America/Fortaleza");
     /*Habilita cenas no App*/
     esp_rmaker_scenes_enable();
    

    /* Criar Dispositivo 1: Lâmpada do Quarto - Arandela */
    esp_rmaker_device_t *relay1_device = esp_rmaker_lightbulb_device_create("L-Quarto1:Arandela", NULL, false);
    esp_rmaker_device_add_cb(relay1_device, write_cb, NULL);
    esp_rmaker_node_add_device(node, relay1_device);

    /* Criar Dispositivo 2: Lâmpada do Quarto - Teto */
    esp_rmaker_device_t *relay2_device = esp_rmaker_switch_device_create("L-Quarto1:Teto", NULL, false);
    esp_rmaker_device_add_cb(relay2_device, write_cb, NULL);
    esp_rmaker_node_add_device(node, relay2_device);

    /* Enable OTA */
    esp_rmaker_ota_enable_default();

    /* Enable Insights */
    app_insights_enable();

    /* Inicia o agente ESP RainMaker */
    esp_rmaker_start();

    /* Inicia o Wi-Fi */
    err = app_network_start(POP_TYPE_RANDOM);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Could not start Wifi. Aborting!!!");
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        abort();
    }
}

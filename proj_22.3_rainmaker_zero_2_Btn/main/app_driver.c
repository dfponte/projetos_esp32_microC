/* Simple GPIO Demo
   
   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <iot_button.h>
#include <esp_rmaker_core.h>
#include <esp_rmaker_standard_params.h> 
#include <app_reset.h>
#include <button_gpio.h>
#include <string.h>

#include "app_priv.h"


/* This is the button that is used for toggling the power */
//Botão de "reset" 
#define BUTTON_GPIO          CONFIG_EXAMPLE_BOARD_BUTTON_GPIO
#define BUTTON_ACTIVE_LEVEL  0

/* This is the GPIO on which the power will be set */
#define OUTPUT_GPIO_RELAY1    CONFIG_EXAMPLE_OUTPUT_GPIO_RELAY1
#define OUTPUT_GPIO_RELAY2    CONFIG_EXAMPLE_OUTPUT_GPIO_RELAY2


//static bool g_power_state = DEFAULT_POWER;

/* This is the button that is used for toggling the power */
//#define BUTTON_GPIO          CONFIG_EXAMPLE_BOARD_BUTTON_GPIO
//#define BUTTON_ACTIVE_LEVEL  0

#define WIFI_RESET_BUTTON_TIMEOUT       3
#define FACTORY_RESET_BUTTON_TIMEOUT    10


//Inicializar o hardware do ESP32S3: 3 GPIOs
void app_driver_init()
{
    button_config_t btn_cfg = {0};
    button_gpio_config_t gpio_cfg = {
        .gpio_num = BUTTON_GPIO,
        .active_level = BUTTON_ACTIVE_LEVEL,
    };
    button_handle_t btn_handle = NULL;
    iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &btn_handle);
   
    if (btn_handle) {
        
        /* Register Wi-Fi reset and factory reset functionality on same button */
        app_reset_button_register(btn_handle, WIFI_RESET_BUTTON_TIMEOUT, FACTORY_RESET_BUTTON_TIMEOUT);
    }

    /* Configure yoput hardware */
    //For example a gpio
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 1,
    };

    //Define quais os pinos serão configurados
    io_conf.pin_bit_mask = ((uint64_t)1 << OUTPUT_GPIO_RELAY1) | ((uint64_t)1 << OUTPUT_GPIO_RELAY2);
    gpio_config(&io_conf);
    gpio_set_level(OUTPUT_GPIO_RELAY1,true); //Logica invertida:desligar 1
    gpio_set_level(OUTPUT_GPIO_RELAY2,true); //Logica invertida:desligar 1
    

}

esp_err_t app_driver_set_gpio(const char* name, bool state) {
    if (strcmp(name,"L-Quarto1:Arandela") == 0) {
        gpio_set_level(OUTPUT_GPIO_RELAY1, !state);
    }
    else if (strcmp(name,"L-Quarto1:Teto") == 0) { // Atenção ao espaço no final!
        gpio_set_level(OUTPUT_GPIO_RELAY2, !state);
    }
    else {
        return ESP_FAIL;
    }
    return ESP_OK;
}


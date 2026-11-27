#include <iot_button.h>
#include <esp_rmaker_core.h>
#include <esp_rmaker_standard_params.h> 
#include <app_reset.h>
#include <button_gpio.h>
#include <string.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_adc/adc_oneshot.h>
#include <esp_log.h>
#include <driver/gpio.h>

#include "app_priv.h"

static const char *TAG = "app_driver";

#define BUTTON_GPIO          CONFIG_EXAMPLE_BOARD_BUTTON_GPIO
#define BUTTON_ACTIVE_LEVEL  0

#define OUTPUT_GPIO_RELAY1   CONFIG_EXAMPLE_OUTPUT_GPIO_RELAY1
#define OUTPUT_GPIO_RELAY2   CONFIG_EXAMPLE_OUTPUT_GPIO_RELAY2

#define WIFI_RESET_BUTTON_TIMEOUT       3
#define FACTORY_RESET_BUTTON_TIMEOUT    10

/* Configuração do ADC:
 * No ESP32-S3: ADC_UNIT_1 + ADC_CHANNEL_0 corresponde ao GPIO 1 (canais 0 a 9 = GPIOs 1 a 10).
 * No ESP32 clássico: ADC_UNIT_1 + ADC_CHANNEL_6 corresponde ao GPIO 34.
 */
    #define ADC_UNIT             ADC_UNIT_1
#define ADC_CHANNEL          ADC_CHANNEL_0
#define ADC_ATTEN            ADC_ATTEN_DB_12 // Permite ler de 0V até ~3.3V

static adc_oneshot_unit_handle_t adc1_handle;
extern esp_rmaker_param_t *volt_param; // Ponteiro declarado no app_priv.h e criado no app_main.c

/* Função para acionar os relés a partir do callback do app_main.c */
esp_err_t app_driver_set_gpio(const char *name, bool state)
{
    if (strcmp(name, "Relay1") == 0) {
        gpio_set_level(OUTPUT_GPIO_RELAY1, state);
    } else if (strcmp(name, "Relay2") == 0) {
        gpio_set_level(OUTPUT_GPIO_RELAY2, state);
    } else {
        return ESP_FAIL;
    }
    return ESP_OK;
}

/* Task que lê o ADC a cada 10 segundos, converte para Volts e envia para a nuvem */
static void adc_read_task(void *arg)
{
    int adc_raw = 0;
    while (1) {
        if (adc_oneshot_read(adc1_handle, ADC_CHANNEL, &adc_raw) == ESP_OK) {
            
            /* Converte o valor bruto (0 a 4095) para Volts (0.0 a 3.3V) */
            float tensao = (adc_raw * 3.3f) / 4095.0f;
            
            /* Arredonda para 2 casas decimais (ex: 2.45 V) */
            tensao = roundf(tensao * 100.0f) / 100.0f;

            ESP_LOGI(TAG, "ADC Bruto: %d | Tensao: %.2f V", adc_raw, tensao);
            
            /* Atualiza o valor em Volts no aplicativo ESP RainMaker */
            if (volt_param) {
                esp_rmaker_param_update_and_report(volt_param, esp_rmaker_float(tensao));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10000)); // Intervalo de 10 segundos para não estourar a cota MQTT
    }
}

void app_driver_init()
{
    /* 1. Configuração do Botão de Reset */
    button_config_t btn_cfg = {0};
    button_gpio_config_t gpio_cfg = {
        .gpio_num = BUTTON_GPIO,
        .active_level = BUTTON_ACTIVE_LEVEL,
    };
    button_handle_t btn_handle = NULL;
    iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &btn_handle);
   
    if (btn_handle) {
        app_reset_button_register(btn_handle, WIFI_RESET_BUTTON_TIMEOUT, FACTORY_RESET_BUTTON_TIMEOUT);
    }

    /* 2. Configuração dos Relés */
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = 1,
        .pin_bit_mask = ((uint64_t)1 << OUTPUT_GPIO_RELAY1) | ((uint64_t)1 << OUTPUT_GPIO_RELAY2),
    };
    gpio_config(&io_conf);

    /* Garante que os relés iniciem desligados */
    gpio_set_level(OUTPUT_GPIO_RELAY1, 0);
    gpio_set_level(OUTPUT_GPIO_RELAY2, 0);

    /* 3. Inicialização do ADC (Oneshot) */
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL, &config));

    /* 4. Cria a task de leitura contínua */
    xTaskCreate(adc_read_task, "adc_read_task", 4096, NULL, 5, NULL);
}

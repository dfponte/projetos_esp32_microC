
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "relay.h"
#include "adc_1.h"

#define LSB_SIZE_3V3         0.0008056f // Valor de 1 bit para escala 6.144V
#define RELAY_PIN 21

static int adc_raw;     // ADC raw data
static const char* TAG = "ADC TEST";

void app_main(void)
{

  relay_init(RELAY_PIN);
  
  adc_oneshot_unit_handle_t adc1_handler = adc_init();

   while(true){
   
    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handler,ADC_CHANNEL_0,&adc_raw));
    
    ESP_LOGI(TAG,"ADC%d Channel[%d] Raw Data: %d",ADC_UNIT_1+1,ADC_CHANNEL_0,adc_raw);
    float voltage = (adc_raw)*(LSB_SIZE_3V3);
    printf("CH0: %d | %.3f V  \n",adc_raw, voltage);
    if(voltage<2.0){
      relay_set_status(RELAY_PIN, true);
    }else{
       relay_set_status(RELAY_PIN,false);
    }
    vTaskDelay(1000/portTICK_PERIOD_MS);
    // Bits 
   }
}
  
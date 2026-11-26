#include <stdio.h>

//RTOS
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

//ESP-IDF
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define LSB_SIZE_3V3  0.0008056f 

static int adc_raw;
static const char* TAG = "ADC ONESHOT";
void app_main(void)
{
  //Ponterio para a unidade de conversão oneshot
  adc_oneshot_unit_handle_t adc1_handler;
   //Como deve funcionar a unidade de conversão
  adc_oneshot_unit_init_cfg_t init_config1 ={
   .unit_id =  ADC_UNIT_1,
   .clk_src = ADC_DIGI_CLK_SRC_DEFAULT,
   .ulp_mode = ADC_ULP_MODE_DISABLE,
  };

  //Inicializar uma unidade de conversão Analógico-Digital (ADC)
  // no modo de leitura única (oneshot).
  adc_oneshot_new_unit(&init_config1,&adc1_handler);

  adc_oneshot_chan_cfg_t config= {
    .bitwidth = ADC_BITWIDTH_12,    //Resolução de 12 bits
    .atten =  ADC_ATTEN_DB_12
  }; 

  adc_oneshot_config_channel(adc1_handler,ADC_CHANNEL_0,&config);

  while (1)
  {
    adc_oneshot_read(adc1_handler,ADC_CHANNEL_0,&adc_raw);
    float voltage = adc_raw*LSB_SIZE_3V3;
    printf("CH0: %d | %.3f \n",adc_raw,voltage);
    vTaskDelay(1000/portTICK_PERIOD_MS);
  }
  

}

#include <stdio.h>
#include "adc_1.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

adc_oneshot_unit_handle_t adc_init(void) {
   
  adc_oneshot_unit_handle_t adc1_handler;
   //Regras de como deve funcionar a unidade de conversão
  adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
        .clk_src = ADC_DIGI_CLK_SRC_DEFAULT, // Opcional (Usa clock padrão se omitido)
        .ulp_mode = ADC_ULP_MODE_DISABLE,    // Opcional (Usa desativado se omitido)
    };

    
    //Inicializar uma unidade de conversão Analógico-Digital (ADC)
  // no modo de leitura única (=oneshot).
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1,&adc1_handler));
  
    //Cria a estrutura para configuração do canal.
  adc_oneshot_chan_cfg_t config = {
    .bitwidth = ADC_BITWIDTH_12,   //Resolução de 12 bits
    .atten = ADC_ATTEN_DB_12       //Suporta até 3 V

  };

  //Configura o canal 
  
 ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handler,ADC_CHANNEL_0,&config));
  
  return adc1_handler;
}
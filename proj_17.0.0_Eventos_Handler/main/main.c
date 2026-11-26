#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_log.h"

static const char *TAG = "AULA_1_EVENTOS";

// 1. DEFINIÇÃO DA FAMÍLIA (BASE) E DOS IDs DOS EVENTOS
// Cria nossa própria "família" de eventos (igual ao WIFI_EVENT que veremos depois)
ESP_EVENT_DEFINE_BASE(AULA_EVENT);

enum {
    EVENTO_SISTEMA_INICIOU,   // ID 0 (parecido com WIFI_EVENT_STA_START)
    EVENTO_SENSOR_LEITURA,    // ID 1 (parecido com IP_EVENT_STA_GOT_IP)
    EVENTO_ALERTA_CRITICO     // ID 2 (parecido com WIFI_EVENT_STA_DISCONNECTED)
};

/* -------------------------------------------------------------------------
 * 2. O MANIPULADOR DE EVENTOS (CALLBACK)
 * Repare que nunca chamamos essa função diretamente no app_main!
 * Quem chama ela é o sistema de eventos do ESP-IDF.
 * ------------------------------------------------------------------------- */
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    // Verifica se o evento pertence à nossa família AULA_EVENT
    if (event_base == AULA_EVENT) {
        
        if (event_id == EVENTO_SISTEMA_INICIOU) {
            ESP_LOGI(TAG, "[event_handler] Recebi aviso: O sistema iniciou!");
            
        } else if (event_id == EVENTO_SENSOR_LEITURA) {
            // Recupera o dado extra enviado junto com o evento (um número inteiro)
            int valor_lido = *((int*) event_data);
            ESP_LOGI(TAG, "[event_handler] Recebi nova leitura do sensor: %d", valor_lido);
            
        } else if (event_id == EVENTO_ALERTA_CRITICO) {
            ESP_LOGE(TAG, "[event_handler] ALERTA! Algo deu errado no sistema!");
        }
    }
}

/* -------------------------------------------------------------------------
 * 3. FUNÇÃO PRINCIPAL
 * ------------------------------------------------------------------------- */
void app_main(void)
{
    ESP_LOGI(TAG, "1. Criando o loop padrao de eventos...");
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    ESP_LOGI(TAG, "2. Registrando o event_handler para escutar AULA_EVENT...");
    ESP_ERROR_CHECK(esp_event_handler_register(
        AULA_EVENT,          // Família que queremos escutar
        ESP_EVENT_ANY_ID,    // Escutar QUALQUER ID dentro dessa família
        &event_handler,      // Função que será chamada automaticamente
        NULL                 // Argumento extra (não precisamos agora)
    ));

    // --- A PARTIR DAQUI SIMULAMOS O HARDWARE DISPARANDO EVENTOS ---

    vTaskDelay(pdMS_TO_TICKS(2000));
    ESP_LOGW(TAG, "--> Disparando EVENTO_SISTEMA_INICIOU...");
    esp_event_post(AULA_EVENT, EVENTO_SISTEMA_INICIOU, NULL, 0, portMAX_DELAY);

    int temperatura = 25;
    for (int i = 0; i < 5; i++) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        temperatura += 5; // Sobe para 30, 35, 40...
        
        ESP_LOGW(TAG, "--> Disparando EVENTO_SENSOR_LEITURA com valor %d...", temperatura);
        // Envia o evento junto com o endereço da variável 'temperatura'
        esp_event_post(AULA_EVENT, EVENTO_SENSOR_LEITURA, &temperatura, sizeof(temperatura), portMAX_DELAY);
    }

    vTaskDelay(pdMS_TO_TICKS(2000));
    ESP_LOGW(TAG, "--> Disparando EVENTO_ALERTA_CRITICO...");
    esp_event_post(AULA_EVENT, EVENTO_ALERTA_CRITICO, NULL, 0, portMAX_DELAY);
}

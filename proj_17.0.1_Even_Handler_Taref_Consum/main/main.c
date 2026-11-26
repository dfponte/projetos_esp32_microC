#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h" // Novo include para Event Groups
#include "freertos/semphr.h"       // Novo include para Semáforos
#include "esp_event.h"
#include "esp_log.h"

static const char *TAG = "AULA_2_SINCRONIA";

// 1. DEFINIÇÃO DA FAMÍLIA (BASE) E DOS IDs DOS EVENTOS
ESP_EVENT_DEFINE_BASE(AULA_EVENT);

enum {
    EVENTO_SISTEMA_INICIOU,   // Simula WIFI_EVENT_STA_START
    EVENTO_SENSOR_PRONTO,     // Simula IP_EVENT_STA_GOT_IP (Tudo OK!)
    EVENTO_ALERTA_CRITICO     // Simula WIFI_EVENT_STA_DISCONNECTED (Falha!)
};

// 2. ESTRUTURAS DO FREERTOS (IGUAL AO CÓDIGO DE WIFI)
static EventGroupHandle_t s_sistema_event_group;
SemaphoreHandle_t sistema_semaphore;

// Bits de controle dentro do Event Group
#define SISTEMA_OK_BIT    BIT0
#define SISTEMA_FALHA_BIT BIT1

/* -------------------------------------------------------------------------
 * 3. O MANIPULADOR DE EVENTOS (CALLBACK)
 * Recebe os eventos e acende os "bits" correspondentes no Event Group.
 * ------------------------------------------------------------------------- */
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data)
{
    if (event_base == AULA_EVENT) {
        
        if (event_id == EVENTO_SISTEMA_INICIOU) {
            ESP_LOGI(TAG, "[event_handler] Sistema iniciou. Aguardando estabilizacao...");
            
        } else if (event_id == EVENTO_SENSOR_PRONTO) {
            int valor_lido = *((int*) event_data);
            ESP_LOGI(TAG, "[event_handler] Sensor calibrado (Valor: %d). Marcando BIT_OK!", valor_lido);
            
            // Acende o BIT0 avisando que deu certo (igual ao GOT_IP)
            xEventGroupSetBits(s_sistema_event_group, SISTEMA_OK_BIT);
            
        } else if (event_id == EVENTO_ALERTA_CRITICO) {
            ESP_LOGE(TAG, "[event_handler] ALERTA CRITICO! Marcando BIT_FALHA!");
            
            // Acende o BIT1 avisando que falhou (igual ao MAX_RETRY)
            xEventGroupSetBits(s_sistema_event_group, SISTEMA_FALHA_BIT);
        }
    }
}

/* -------------------------------------------------------------------------
 * 4. TAREFA CONSUMIDORA (SIMULA A HTTP_CLIENT_TASK)
 * Ela nasce travada esperando o semáforo ser liberado pelo sistema principal.
 * ------------------------------------------------------------------------- */
void tarefa_consumidora(void *pvParameters)
{
    ESP_LOGW(TAG, "[Task Consumidora] Fui criada, mas estou TRAVADA esperando o semaforo...");
    
    // Trava aqui até alguém dar xSemaphoreGive(sistema_semaphore)
    xSemaphoreTake(sistema_semaphore, portMAX_DELAY);

    ESP_LOGI(TAG, "[Task Consumidora] SEMAFORO LIBERADO! Agora posso trabalhar!");

    while (1) {
        ESP_LOGI(TAG, "[Task Consumidora] Enviando dados para a nuvem...");
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

/* -------------------------------------------------------------------------
 * 5. FUNÇÃO PRINCIPAL (SIMULA O WIFI_INIT_STA)
                                    Função Produtora
 * ------------------------------------------------------------------------- */
void app_main(void)
{
    // Passo A: Cria o Semáforo e o Grupo de Eventos ANTES de iniciar qualquer tarefa
    sistema_semaphore = xSemaphoreCreateBinary();
    s_sistema_event_group = xEventGroupCreate();

    // Passo B: Cria a tarefa que vai ficar esperando o sinal verde
    xTaskCreate(tarefa_consumidora, "tarefa_consumidora", 4096, NULL, 5, NULL);

    // Passo C: Inicializa o loop de eventos e registra o callback
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(AULA_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));

    // --- SIMULAÇÃO DO HARDWARE DISPARANDO EVENTOS ---
    vTaskDelay(pdMS_TO_TICKS(2000));
    esp_event_post(AULA_EVENT, EVENTO_SISTEMA_INICIOU, NULL, 0, portMAX_DELAY);

    vTaskDelay(pdMS_TO_TICKS(3000));
    int calibracao = 100;
    ESP_LOGW(TAG, "--> Hardware avisou que o sensor esta pronto!");
    esp_event_post(AULA_EVENT, EVENTO_SENSOR_PRONTO, &calibracao, sizeof(calibracao), portMAX_DELAY);

    // Passo D: A função principal fica parada aqui esperando OU o BIT_OK OU o BIT_FALHA
    ESP_LOGI(TAG, "[app_main] Aguardando EventGroup decidir se deu OK ou FALHA...");
    EventBits_t bits = xEventGroupWaitBits(
        s_sistema_event_group,
        SISTEMA_OK_BIT | SISTEMA_FALHA_BIT, // Escuta os dois bits
        pdFALSE,                            // Não apaga os bits ao ler
        pdFALSE,                            // Basta UM deles acontecer (OU)
        portMAX_DELAY                       // Espera para sempre
    );

    // Passo E: Avalia o resultado e libera o Semáforo se tudo deu certo
    if (bits & SISTEMA_OK_BIT) {
        ESP_LOGI(TAG, "[app_main] Sucesso confirmado! Liberando o semaforo para a Task...");
        xSemaphoreGive(sistema_semaphore); // Destrava a tarefa_consumidora!
    } else if (bits & SISTEMA_FALHA_BIT) {
        ESP_LOGE(TAG, "[app_main] Falha confirmada! O semaforo NAO sera liberado.");
    }
}


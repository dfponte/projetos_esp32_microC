#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_log.h"

static const char *TAG = "AULA_SEMAFORO";

// Definição dos bits de evento
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

// Handles globais
SemaphoreHandle_t wifi_semaphore;
EventGroupHandle_t s_wifi_event_group;

/* -------------------------------------------------------------------------
 * 1. TAREFA SIMULADORA DE HARDWARE (Simula o roteador/driver Wi-Fi)
 * ------------------------------------------------------------------------- */
void tarefa_simula_conexao_hardware(void *pvParameters) {
    ESP_LOGW(TAG, "[Hardware] Procurando roteador e negociando IP...");
    
    // Simula o tempo real de conexão (4 segundos)
    vTaskDelay(pdMS_TO_TICKS(4000));

    ESP_LOGW(TAG, "[Hardware] IP obtido com sucesso! Sinalizando evento...");
    
    // Ativa o bit indicando sucesso na conexão
    xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);

    // Encerra a tarefa de simulação
    vTaskDelete(NULL);
}

/* -------------------------------------------------------------------------
 * 2. FUNÇÃO WIFI_INIT_STA (Inicializa e libera o semáforo)
 * ------------------------------------------------------------------------- */
void wifi_init_sta(void) {
    wifi_semaphore = xSemaphoreCreateBinary();
    s_wifi_event_group = xEventGroupCreate();

    ESP_LOGI(TAG, "[Init] Iniciando driver Wi-Fi simulado...");

    xTaskCreate(tarefa_simula_conexao_hardware, "sim_hw", 2048, NULL, 5, NULL);

    ESP_LOGI(TAG, "[Init] Aguardando o evento de conexao...");

    EventBits_t bits = xEventGroupWaitBits(
        s_wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        portMAX_DELAY
    );

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "[Init] Conectado! Entregando o semaforo (Give)...");
        xSemaphoreGive(wifi_semaphore); // <--- Libera a http_client_task!
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "[Init] Falha na conexao. Semaforo continua bloqueado.");
    }
}

/* -------------------------------------------------------------------------
 * 3. TAREFA CLIENTE HTTP (Aguarda o semáforo para fazer requisições)
 * ------------------------------------------------------------------------- */
void http_client_task(void *pvParameters) {
    ESP_LOGI(TAG, "[HTTP Client] Tarefa iniciada. Aguardando semaforo do Wi-Fi...");

    // Bloqueia a tarefa até que wifi_init_sta execute o xSemaphoreGive
    if (xSemaphoreTake(wifi_semaphore, portMAX_DELAY) == pdTRUE) {
        ESP_LOGI(TAG, "[HTTP Client] Semaforo obtido! Iniciando requisicoes HTTP...");
        
        while (1) {
            ESP_LOGI(TAG, "[HTTP Client] >> GET http://exemplo.com -> Status 200 OK");
            vTaskDelay(pdMS_TO_TICKS(3000));
        }
    }
}

/* -------------------------------------------------------------------------
 * 4. FUNÇÃO PRINCIPAL
 * ------------------------------------------------------------------------- */
void app_main(void) {
    // 1. Prepara o semáforo e aguarda a conexão simulada
    wifi_init_sta();

    // 2. Cria a tarefa do cliente HTTP com 4096 bytes de stack e prioridade 5
    xTaskCreate(&http_client_task, "http_client_task", 4096, NULL, 5, NULL);
}

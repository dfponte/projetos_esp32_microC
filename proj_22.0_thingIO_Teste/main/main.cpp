#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "thinger/iotmp/client.hpp" // Cabeçalho do componente iotmp-espidf

// --- CONFIGURAÇÕES DE REDE E THINGER.IO ---
#define WIFI_SSID      "GalaxyDp"
#define WIFI_PASS      "Daniel13%"

#define THINGER_USER   "dfponte"
#define DEVICE_ID      "esp32_s3_ID"
#define DEVICE_CRED    "$7Jj%NM-h3Gl#pkP"

// --- DEFINIÇÃO DOS PINOS ---
#define PIN_RELE       GPIO_NUM_2   // GPIO 2 (geralmente tem um LED azul na placa para teste)
#define PIN_BOTAO      GPIO_NUM_0   // GPIO 21 (botão BOOT da própria placa ESP32)

static const char *TAG = "THINGER_APP";
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0

// Instância global do cliente Thinger.io (sem argumentos)
thinger::iotmp::client thing;

// Tratador de eventos do Wi-Fi
static void event_handler(void* arg, esp_event_base_t event_base,
                          int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        esp_wifi_connect();
        ESP_LOGW(TAG, "Tentando reconectar ao Wi-Fi...");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Conectado! IP: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_init_sta(void) {
    s_wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, NULL);

    wifi_config_t wifi_config = {};
    strcpy((char*)wifi_config.sta.ssid, WIFI_SSID);
    strcpy((char*)wifi_config.sta.password, WIFI_PASS);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Aguarda até obter o endereço IP antes de prosseguir
    xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
}

//--------------------------------

// 1. Deixe a variável e a função FORA (e acima) do app_main()
bool estado_rele = false; // Apague a outra declaração que estava na linha 85

void gerenciar_rele(thinger::iotmp::input& in) {
    if (in.is_empty()) {
        in = estado_rele;
        return;
    }
    estado_rele = (bool)in;
    gpio_set_level(PIN_RELE, estado_rele);
    ESP_LOGI(TAG, "Comando remoto -> Relé: %s", estado_rele ? "LIGADO" : "DESLIGADO");
}

void ler_botao(thinger::iotmp::output& out) {
    // Retorna verdadeiro (true) se o pino estiver em nível baixo (pressionado)
    out = (gpio_get_level(PIN_BOTAO) == 0);
}

void registrar_alerta_botao() {
    thinger::iotmp::iotmp_value alerta;
    alerta["evento"] = "Botao pressionado na placa";
    alerta["estado"] = 1;
    
    thing.write_bucket("alertas_botao", alerta);
}

//--------------------------------

extern "C" void app_main(void) {
    // 1. Configura as credenciais do Thinger.io
    thing.set_credentials(THINGER_USER, DEVICE_ID, DEVICE_CRED);

    // 2. Inicializa a partição NVS na Flash
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

  
    gpio_reset_pin(PIN_RELE);
    gpio_set_direction(PIN_RELE, GPIO_MODE_INPUT_OUTPUT);
    gpio_set_level(PIN_RELE, 0); // Começa desligado

    gpio_reset_pin(PIN_BOTAO);
    gpio_set_direction(PIN_BOTAO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(PIN_BOTAO, GPIO_PULLUP_ONLY); // Botão BOOT fecha contato com o GND (0)

    // 4. Conecta ao Wi-Fi
    wifi_init_sta();
//-----------------------------------------------------------
    // 5. Define o recurso de controle do RELÉ (Recebe comando do Dashboard)
      // 5. Define o recurso de controle do RELÉ (Recebe comando do Dashboard)
   // 1. Variável global para guardar o estado atual (no topo do código)

   thing["rele"] = gerenciar_rele; // 
 //----------------------------------------
    // 6. Define o recurso de leitura do BOTÃO (Para visualização em tempo real)
      // 6. Recurso de leitura do BOTÃO (retornando booleano direto)
     // 6. Recurso de leitura do BOTÃO (booleano direto na raiz)
  thing["botao"] = ler_botao;

    // 7. Inicia a comunicação com o Thinger.io em uma task dedicada
    thing.start();

    // 8. Loop principal monitorando o botão físico para enviar aviso imediato
    bool ultimo_estado_botao = false;

    while (true) {
      // 1 = encostado no GND | 0 = retirado do GND
    int estado_atual = (gpio_get_level(PIN_BOTAO) == 0) ? 1 : 0;

    // Entra aqui TANTO ao colocar no GND (0 -> 1) QUANTO ao retirar (1 -> 0)
    if (estado_atual != ultimo_estado_botao) {
        ESP_LOGW(TAG, "Mudança detectada -> Estado: %d", estado_atual);

        // Solicita atualização no Thinger.io nos dois casos!
        thing.stream("botao");

        // Grava no histórico (Data Bucket) apenas quando encostar no GND (1)
       if (estado_atual == 1) {
        registrar_alerta_botao();
     }


        ultimo_estado_botao = estado_atual;
    }

    vTaskDelay(pdMS_TO_TICKS(50));
    }
}

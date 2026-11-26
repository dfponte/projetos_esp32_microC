#include <stdio.h>

#include "esp_log.h"
#include "nvs_flash.h"

static const char *TAG = "Passo 1";

void app_main(void) {
    // 1. Inicializa a NVS (obrigatório antes de usar Wi-Fi no futuro)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 2. Testa o sistema de logs
    ESP_LOGI(TAG, "Sistema NVS pronto! Base concluida.");
}

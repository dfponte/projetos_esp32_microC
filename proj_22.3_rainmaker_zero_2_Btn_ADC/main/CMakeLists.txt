idf_component_register(SRCS "app_main.c" "app_driver.c" "app_event.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_adc nvs_flash esp_driver_gpio esp_event)

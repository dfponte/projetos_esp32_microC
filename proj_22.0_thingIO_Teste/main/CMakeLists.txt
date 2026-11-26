idf_component_register(SRCS "main.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES iotmp-espidf esp-tls esp_wifi nvs_flash esp_timer driver)

/*
   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <esp_rmaker_core.h>
#include <esp_err.h>

//#define DEFAULT_POWER  true

void app_driver_init(void);
int app_driver_set_state(bool state);
bool app_driver_get_state(void);

esp_err_t app_driver_set_gpio(const char* name,bool state);
void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
extern esp_rmaker_param_t *volt_param;


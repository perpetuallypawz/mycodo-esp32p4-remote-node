#pragma once

#include "FreeRTOS.h"

TickType_t xTaskGetTickCount(void);

#define pdPASS 1
int xTaskCreate(void (*task)(void *), const char *name, uint32_t stack_size,
                void *arg, unsigned priority, void **handle);
void vTaskDelete(void *handle);

#pragma once
#include "esp_err.h"

typedef struct { int chan_id, voltage_mv; } esp_ldo_channel_config_t;
typedef void *esp_ldo_channel_handle_t;
esp_err_t esp_ldo_acquire_channel(const esp_ldo_channel_config_t *config,
                                  esp_ldo_channel_handle_t *handle);

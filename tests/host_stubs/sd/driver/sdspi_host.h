#pragma once

typedef struct { int slot, max_freq_khz; } sdmmc_host_t;
typedef struct { int host_id, gpio_cs; } sdspi_device_config_t;

#define SDSPI_HOST_DEFAULT() {0}
#define SDSPI_DEVICE_CONFIG_DEFAULT() {0}

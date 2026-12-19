#pragma once
#include <stdbool.h>
#include "driver/sdspi_host.h"
#include "esp_err.h"

typedef struct { bool format_if_mount_failed; int max_files; } esp_vfs_fat_mount_config_t;
typedef struct { int id; } sdmmc_card_t;

esp_err_t esp_vfs_fat_sdspi_mount(const char *path, const sdmmc_host_t *host,
                                  const sdspi_device_config_t *device,
                                  const esp_vfs_fat_mount_config_t *config,
                                  sdmmc_card_t **card);
esp_err_t esp_vfs_fat_sdcard_unmount(const char *path, sdmmc_card_t *card);

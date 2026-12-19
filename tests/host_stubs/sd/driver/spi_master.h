#pragma once
#include "esp_err.h"

enum { SPI2_HOST = 2, SPI_DMA_CH_AUTO = -1, GPIO_NUM_42 = 42 };
typedef struct {
    int mosi_io_num, miso_io_num, sclk_io_num;
    int quadwp_io_num, quadhd_io_num, data4_io_num, data5_io_num;
    int data6_io_num, data7_io_num, max_transfer_sz;
} spi_bus_config_t;

esp_err_t spi_bus_initialize(int host, const spi_bus_config_t *config, int dma);
esp_err_t spi_bus_free(int host);

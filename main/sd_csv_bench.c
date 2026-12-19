#include "sd_csv_bench.h"

#include <fcntl.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_ldo_regulator.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define SD_MOUNT "/sdbench"
#define SD_SPI SPI2_HOST
#define SD_MARK "SD CSV BENCH"

static const char *TAG = "sd_csv";
static QueueHandle_t s_rows;
// Retain the board's SD pad supply through the whole powered bench session.
static esp_ldo_channel_handle_t s_io_rail;
static bool s_seen_first;
static int64_t s_last_ms;
static unsigned s_offered;

/* Ordinary zero-initialized RAM. Only the worker publishes after launch. */
static portMUX_TYPE s_status_lock = portMUX_INITIALIZER_UNLOCKED;
static sd_csv_status_t s_status;
static bool s_started;

sd_csv_status_t sd_csv_bench_status(void)
{
    portENTER_CRITICAL(&s_status_lock);
    const sd_csv_status_t copy = s_status;
    portEXIT_CRITICAL(&s_status_lock);
    return copy;
}

static void publish_status(sd_csv_phase_t phase, unsigned synced_rows)
{
    portENTER_CRITICAL(&s_status_lock);
    s_status = (sd_csv_status_t){phase, synced_rows};
    portEXIT_CRITICAL(&s_status_lock);
}

static bool write_sync(int fd, const char *data, size_t len)
{
    while (len != 0) {
        const ssize_t n = write(fd, data, len);
        if (n <= 0) {
            return false;
        }
        data += n;
        len -= (size_t)n;
    }
    return fsync(fd) == 0;
}

static int open_new_csv(char *path, size_t cap)
{
    const uint32_t id = esp_random() & UINT32_C(0x0fffffff);
    const int n = snprintf(path, cap, SD_MOUNT "/B%07" PRIX32 ".CSV", id);
    if (n < 0 || (size_t)n >= cap) {
        return -1;
    }
    // A filename collision ends this run without touching the existing file.
    return open(path, O_WRONLY | O_CREAT | O_EXCL, 0644);
}

static void csv_task(void *unused)
{
    (void)unused;
    unsigned count = 0;
    int64_t queued_us;
    sdmmc_card_t *card = NULL;
    bool bus_started = false;
    bool mounted = false;
    bool storage_ok = false;
    int fd = -1;
    char path[32];
    static const char header[] = "row,queued_uptime_ms,sampled_at_utc,clock_quality,source,mycodo_saved\r\n";

    // No SD access until the normal app has already queued a heartbeat.
    if (xQueueReceive(s_rows, &queued_us, pdMS_TO_TICKS(120000)) != pdTRUE) {
        publish_status(SD_CSV_ERROR_UNKNOWN, 0);
        ESP_LOGI(TAG, SD_MARK ": no usable heartbeat; storage untouched");
        vTaskDelete(NULL);
        return;
    }

    publish_status(SD_CSV_WRITING, 0);
    // LCD-7B schematic: the GPIO39-48 signal bank is supplied by VO4.
    // The card's separate 3.3 V switch is already enabled by the board's
    // pull-down on GPIO45; leave that pin untouched. SPI2 keeps our I/O out
    // of the SDMMC peripheral managed by ESP-HOSTED for the C6.
    const esp_ldo_channel_config_t io = {.chan_id = 4, .voltage_mv = 3300};
    esp_err_t err = esp_ldo_acquire_channel(&io, &s_io_rail);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, SD_MARK ": I/O supply unavailable (%s)", esp_err_to_name(err));
        goto done;
    }
    const spi_bus_config_t bus = {
        .mosi_io_num = 44, .miso_io_num = 39, .sclk_io_num = 43,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
        .data4_io_num = -1, .data5_io_num = -1, .data6_io_num = -1, .data7_io_num = -1,
        .max_transfer_sz = 4096,
    };
    err = spi_bus_initialize(SD_SPI, &bus, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, SD_MARK ": SPI2 busy or unavailable (%s)", esp_err_to_name(err));
        goto done;
    }
    bus_started = true;
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SD_SPI;
    host.max_freq_khz = 4000;
    sdspi_device_config_t device = SDSPI_DEVICE_CONFIG_DEFAULT();
    device.host_id = SD_SPI;
    device.gpio_cs = GPIO_NUM_42;
    const esp_vfs_fat_mount_config_t mount = {.format_if_mount_failed = false, .max_files = 1};
    err = esp_vfs_fat_sdspi_mount(SD_MOUNT, &host, &device, &mount, &card);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, SD_MARK ": card missing or unreadable; no format (%s)", esp_err_to_name(err));
        goto done;
    }
    mounted = true;

    fd = open_new_csv(path, sizeof(path));
    if (fd < 0 || !write_sync(fd, header, sizeof(header) - 1U)) {
        ESP_LOGW(TAG, SD_MARK ": could not create or sync a new CSV");
        goto done;
    }
    ESP_LOGI(TAG, SD_MARK ": new CSV %s", path);
    do {
        char line[128];
        // There is no trusted UTC clock in this bench build. Leave it blank.
        const int n = snprintf(line, sizeof(line),
            "%u,%" PRIi64 ",,unsynced,board_mqtt_queue,unverified\r\n",
            count + 1U, queued_us / 1000);
        if (n <= 0 || (size_t)n >= sizeof(line) || !write_sync(fd, line, (size_t)n)) {
            ESP_LOGW(TAG, SD_MARK ": row write or sync failed");
            goto done;
        }
        ++count;
        publish_status(SD_CSV_WRITING, count);
        ESP_LOGI(TAG, SD_MARK ": row %u synced", count);
    } while (count < SD_CSV_ROW_LIMIT && xQueueReceive(s_rows, &queued_us, pdMS_TO_TICKS(45000)) == pdTRUE);
    storage_ok = count == SD_CSV_ROW_LIMIT && fd >= 0 && mounted && bus_started;
done:
    publish_status(SD_CSV_CLEANUP, count);
    if (fd >= 0 && close(fd) != 0) {
        storage_ok = false;
    }
    if (mounted && esp_vfs_fat_sdcard_unmount(SD_MOUNT, card) != ESP_OK) {
        storage_ok = false;
    }
    if (bus_started && spi_bus_free(SD_SPI) != ESP_OK) {
        storage_ok = false;
    }
    publish_status(storage_ok ? SD_CSV_COMPLETE : SD_CSV_ERROR_UNKNOWN, count);
    ESP_LOGI(TAG, SD_MARK ": finished; %u rows synced, complete=%s", count,
             storage_ok ? "yes; power down before removal" : "no; keep card inserted");
    // Queue and LDO handle deliberately remain allocated until this bench
    // build reboots. No remount, background retry or hot-plug support.
    vTaskDelete(NULL);
}

void sd_csv_bench_start(void)
{
    /* The new task can finish before xTaskCreate returns. Claim this boot
     * and publish Waiting first, then leave a successful launch alone. */
    portENTER_CRITICAL(&s_status_lock);
    const bool already_started = s_started;
    if (!already_started) {
        s_started = true;
        s_status = (sd_csv_status_t){SD_CSV_WAITING, 0};
    }
    portEXIT_CRITICAL(&s_status_lock);
    if (already_started) {
        return;
    }

    s_rows = xQueueCreate(SD_CSV_ROW_LIMIT, sizeof(int64_t));
    if (s_rows == NULL) {
        publish_status(SD_CSV_ERROR_UNKNOWN, 0);
        ESP_LOGW(TAG, SD_MARK ": no queue; disabled");
        return;
    }
    if (xTaskCreate(csv_task, "sd_csv_bench", 6144, NULL, 2, NULL) != pdPASS) {
        vQueueDelete(s_rows);
        s_rows = NULL;
        publish_status(SD_CSV_ERROR_UNKNOWN, 0);
        ESP_LOGW(TAG, SD_MARK ": no worker; disabled");
    }
}

void sd_csv_bench_offer(int64_t queued_us)
{
    // Compare at CSV precision so distinct timestamps cannot print the same uptime.
    const int64_t queued_ms = queued_us / 1000;
    if (s_rows == NULL || queued_us <= 0 || s_offered >= SD_CSV_ROW_LIMIT ||
        (s_seen_first && queued_ms <= s_last_ms)) {
        return;
    }
    s_last_ms = queued_ms;
    // The first observation may be the connection event, not a periodic row.
    if (!s_seen_first) {
        s_seen_first = true;
        return;
    }
    if (xQueueSend(s_rows, &queued_us, 0) == pdTRUE) {
        ++s_offered;
    }
}

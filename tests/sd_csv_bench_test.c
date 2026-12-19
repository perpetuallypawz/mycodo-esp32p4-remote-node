/* Compile this file alone. The real worker runs synchronously against a
 * scripted queue and an in-memory file. No ESP-IDF or board is involved. */
#ifdef NDEBUG
#error SD lifecycle tests require assertions
#endif

#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define MYCODO_BENCH_SD_CSV 1
#include "freertos/FreeRTOS.h"
#include "esp_log.h"

/* Track critical-section boundaries on the synchronous test thread. */
static void host_lock(portMUX_TYPE *lock)
{
    assert(*lock == 0);
    *lock = 1;
}

static void host_unlock(portMUX_TYPE *lock)
{
    assert(*lock == 1);
    *lock = 0;
}

#undef portENTER_CRITICAL
#undef portEXIT_CRITICAL
#define portENTER_CRITICAL host_lock
#define portEXIT_CRITICAL host_unlock
static void capture_log(const char *tag, const char *format, ...);
#undef ESP_LOGI
#undef ESP_LOGW
#define ESP_LOGI capture_log
#define ESP_LOGW capture_log
#include "../main/sd_csv_bench.c"
#undef open
#undef write
#undef fsync
#undef close

/* Literal bytes expected at each sync, independent of the production formatter. */
static const char *const records[] = {
    "row,queued_uptime_ms,sampled_at_utc,clock_quality,source,mycodo_saved\r\n",
    "1,30001,,unsynced,board_mqtt_queue,unverified\r\n",
    "2,60002,,unsynced,board_mqtt_queue,unverified\r\n",
    "3,90003,,unsynced,board_mqtt_queue,unverified\r\n",
    "4,120004,,unsynced,board_mqtt_queue,unverified\r\n"
};
static const int64_t samples[] = {30001901, 60002001, 90003000, 120004567};

enum injection {
    NORMAL, DUPLICATES, FULL_ONCE, DURING_SYNC, IMMEDIATE,
    NO_QUEUE, NO_TASK, NO_RAIL, NO_BUS, NO_CARD, MOUNT_FAIL, COLLISION,
    SHORT_WRITES, HEADER_WRITE, ROW_WRITE, ZERO_WRITE, PARTIAL_ERROR,
    HEADER_SYNC, ROW_SYNC, CLOSE_FAIL, UNMOUNT_FAIL, RELEASE_FAIL
};

struct fake_queue {
    int64_t items[4];
    unsigned head, count;
};
static struct {
    enum injection inject;
    const char *remaining;
    struct fake_queue queue;
    void (*worker)(void *);
    sd_csv_phase_t expected_terminal;
    bool offering, terminated;
    unsigned sends, receives, syncs, row_logs;
    size_t offset;
    char last_log[160];
    sdmmc_card_t card;
} f;

static void check_status(sd_csv_phase_t phase, unsigned rows)
{
    assert(s_status_lock == 0);
    const sd_csv_status_t status = sd_csv_bench_status();
    assert(s_status_lock == 0);
    assert(status.phase == phase && status.synced_rows == rows);
    assert(sd_csv_ready_for_power_down(status) == (phase == SD_CSV_COMPLETE && rows == 4));
}

/* Consume an independent expected call sequence. In particular, no storage
 * or task operations may run on the heartbeat producer's call stack. */
static void expect_call(const char *operation)
{
    assert(s_status_lock == 0);
    const size_t length = strlen(operation);
    assert(!f.offering && !f.terminated);
    assert(strncmp(f.remaining, operation, length) == 0);
    f.remaining += length;
}

static void capture_log(const char *tag, const char *format, ...)
{
    assert(s_status_lock == 0);
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(f.last_log, sizeof(f.last_log), format, args);
    va_end(args);
    assert(n > 0 && (size_t)n < sizeof(f.last_log));
    assert(strcmp(tag, "sd_csv") == 0 && !f.terminated);
    if (strstr(f.last_log, "row ") && strstr(f.last_log, " synced")) {
        char expected[48];
        ++f.row_logs;
        snprintf(expected, sizeof(expected), "SD CSV BENCH: row %u synced", f.row_logs);
        assert(strcmp(f.last_log, expected) == 0 && f.syncs == f.row_logs + 1);
        check_status(SD_CSV_WRITING, f.row_logs);
    }
    if (strstr(f.last_log, "complete=")) {
        check_status(f.expected_terminal, f.row_logs);
        expect_call("result ");
    }
}

QueueHandle_t xQueueCreate(unsigned length, size_t item_size)
{
    expect_call("queue ");
    check_status(SD_CSV_WAITING, 0);
    assert(length == 4 && item_size == sizeof(int64_t));
    return f.inject == NO_QUEUE ? NULL : &f.queue;
}

static void offer(int64_t sample);

int xTaskCreate(void (*task)(void *), const char *name, uint32_t stack_size,
                void *arg, unsigned priority, void **handle)
{
    expect_call("task ");
    check_status(SD_CSV_WAITING, 0);
    assert(task && name && stack_size && priority && !arg && !handle);
    if (f.inject == NO_TASK) {
        return 0;
    }
    f.worker = task;
    if (f.inject == IMMEDIATE) {
        /* Exercise a worker finishing before the starter regains control. */
        offer(1000000);
        for (unsigned i = 0; i < 4; ++i) {
            offer(samples[i]);
        }
        task(arg);
        check_status(SD_CSV_COMPLETE, 4);
    }
    return pdPASS;
}

void vQueueDelete(QueueHandle_t queue)
{
    expect_call("discard ");
    assert(queue == &f.queue);
}

void vTaskDelete(void *handle)
{
    expect_call("exit ");
    check_status(f.expected_terminal, f.row_logs);
    assert(!handle);
    f.terminated = true;
}

static void offer(int64_t sample)
{
    f.offering = true;
    sd_csv_bench_offer(sample);
    f.offering = false;
}

int xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    assert(s_status_lock == 0);
    assert(f.offering && q == &f.queue && wait == 0);
    ++f.sends;
    if (q->count == 4 || (f.inject == FULL_ONCE && f.sends == 1)) {
        return 0;
    }
    q->items[(q->head + q->count) % 4] = *(const int64_t *)item;
    ++q->count;
    return pdTRUE;
}

int xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    assert(q == &f.queue);
    check_status(f.receives == 0 ? SD_CSV_WAITING : SD_CSV_WRITING, f.row_logs);
    assert(wait == pdMS_TO_TICKS(f.receives == 0 ? 120000 : 45000));
    expect_call(f.receives == 0 ? "wait " : "next ");
    ++f.receives;
    if (!q->count) {
        return 0;
    }
    *(int64_t *)item = q->items[q->head];
    q->head = (q->head + 1) % 4;
    --q->count;
    return pdTRUE;
}

esp_err_t esp_ldo_acquire_channel(const esp_ldo_channel_config_t *config,
                                  esp_ldo_channel_handle_t *handle)
{
    expect_call("rail ");
    check_status(SD_CSV_WRITING, 0);
    assert(config->chan_id == 4 && config->voltage_mv == 3300);
    if (f.inject == NO_RAIL) {
        return ESP_FAIL;
    }
    *handle = &f;
    return ESP_OK;
}

esp_err_t spi_bus_initialize(int host, const spi_bus_config_t *config, int dma)
{
    expect_call("spi ");
    assert(host == SPI2_HOST && dma == SPI_DMA_CH_AUTO);
    assert(config->mosi_io_num == 44 && config->miso_io_num == 39 && config->sclk_io_num == 43);
    return f.inject == NO_BUS ? ESP_FAIL : ESP_OK;
}

esp_err_t esp_vfs_fat_sdspi_mount(const char *path, const sdmmc_host_t *host,
                                  const sdspi_device_config_t *device,
                                  const esp_vfs_fat_mount_config_t *config,
                                  sdmmc_card_t **card)
{
    expect_call("mount ");
    check_status(SD_CSV_WRITING, 0);
    assert(strcmp(path, "/sdbench") == 0 && !config->format_if_mount_failed);
    assert(host->slot == SPI2_HOST && host->max_freq_khz == 4000);
    assert(device->host_id == SPI2_HOST && device->gpio_cs == GPIO_NUM_42);
    /* An error with a non-null output must still not trigger unmount. */
    *card = f.inject == NO_CARD ? NULL : &f.card;
    return f.inject == NO_CARD || f.inject == MOUNT_FAIL ? ESP_FAIL : ESP_OK;
}

uint32_t esp_random(void)
{
    expect_call("random ");
    return UINT32_C(0xF00ABC12);
}

enum { FAKE_FD = 17 };

int sd_test_open(const char *path, int flags, int mode)
{
    expect_call("open ");
    assert(strcmp(path, "/sdbench/B00ABC12.CSV") == 0);
    assert(flags == (O_WRONLY | O_CREAT | O_EXCL) && mode == 0644);
    if (f.inject == COLLISION) {
        errno = EEXIST;
        return -1;
    }
    return FAKE_FD;
}

ssize_t sd_test_write(int fd, const void *data, size_t length)
{
    expect_call("write ");
    if (f.worker) {
        check_status(SD_CSV_WRITING, f.row_logs);
    }
    assert(fd == FAKE_FD && f.syncs < 5 && length > 0);
    const char *record = records[f.syncs];
    assert(f.offset < strlen(record) && length == strlen(record) - f.offset);
    assert(memcmp(data, record + f.offset, length) == 0);
    if ((f.syncs == 0 && f.inject == HEADER_WRITE) ||
        (f.syncs == 2 && f.inject == ROW_WRITE)) {
        return -1;
    }
    if (f.syncs == 2 && f.inject == ZERO_WRITE) {
        return 0;
    }
    if (f.syncs == 2 && f.inject == PARTIAL_ERROR && f.offset != 0) {
        return -1;
    }
    if (!f.offset && (f.inject == SHORT_WRITES || (f.syncs == 2 && f.inject == PARTIAL_ERROR))) {
        length = 7;
    }
    f.offset += length;
    return (ssize_t)length;
}

int sd_test_fsync(int fd)
{
    expect_call("sync ");
    if (f.worker) {
        check_status(SD_CSV_WRITING, f.row_logs);
    }
    assert(fd == FAKE_FD && f.syncs < 5 && f.offset == strlen(records[f.syncs]));
    if ((f.inject == HEADER_SYNC && f.syncs == 0) || (f.inject == ROW_SYNC && f.syncs == 2)) {
        return -1;
    }
    if (f.inject == DURING_SYNC && f.syncs == 1) {
        /* Simulate the main loop offering more heartbeats while SD is busy. */
        offer(samples[1]);
        offer(samples[2]);
        offer(samples[3]);
        offer(150000000);
        assert(f.sends == 4 && f.queue.count == 3);
        check_status(SD_CSV_WRITING, 0);
    }
    f.offset = 0;
    ++f.syncs;
    return 0;
}

int sd_test_close(int fd)
{
    expect_call("close ");
    check_status(SD_CSV_CLEANUP, f.row_logs);
    assert(fd == FAKE_FD);
    return f.inject == CLOSE_FAIL ? -1 : 0;
}

esp_err_t esp_vfs_fat_sdcard_unmount(const char *path, sdmmc_card_t *card)
{
    expect_call("unmount ");
    check_status(SD_CSV_CLEANUP, f.row_logs);
    assert(strcmp(path, "/sdbench") == 0 && card == &f.card);
    return f.inject == UNMOUNT_FAIL ? ESP_FAIL : ESP_OK;
}

esp_err_t spi_bus_free(int host)
{
    expect_call("release ");
    check_status(SD_CSV_CLEANUP, f.row_logs);
    assert(host == SPI2_HOST);
    return f.inject == RELEASE_FAIL ? ESP_FAIL : ESP_OK;
}

/* Each script spells out what must happen, including the cleanup required
 * for the resources acquired by that point. An empty queue means timeout. */
#define START "queue task "
#define FIRST START "wait "
#define MOUNT FIRST "rail spi mount "
#define OPEN_FILE MOUNT "random open "
#define RECORD "write sync "
#define ONE_ROW OPEN_FILE RECORD RECORD
#define NEXT_ROW "next " RECORD
#define FOUR_ROWS ONE_ROW NEXT_ROW NEXT_ROW NEXT_ROW
#define FINISH "result exit "
#define CLEANUP "close unmount release " FINISH
#define SHORT_RECORD "write write sync "
#define SUCCESS "finished; 4 rows synced, complete=yes; power down before removal"
#define FAILED(n) "finished; " #n " rows synced, complete=no; keep card inserted"

static const struct scenario {
    const char *name;
    enum injection inject;
    unsigned initial_rows;
    const char *calls;
    unsigned synced_rows;
    const char *last_message;
} cases[] = {
    {"four rows", NORMAL, 4, FOUR_ROWS CLEANUP, 4, SUCCESS},
    {"immediate worker completion and fresh boot", IMMEDIATE, 4, FOUR_ROWS CLEANUP, 4, SUCCESS},
    {"short header and row writes", SHORT_WRITES, 4,
        OPEN_FILE SHORT_RECORD SHORT_RECORD "next " SHORT_RECORD "next " SHORT_RECORD
        "next " SHORT_RECORD CLEANUP, 4, SUCCESS},
    {"duplicate and regressing timestamps", DUPLICATES, 4, FOUR_ROWS CLEANUP, 4, SUCCESS},
    {"queue full then four accepted offers", FULL_ONCE, 4, FOUR_ROWS CLEANUP, 4, SUCCESS},
    {"offers during first row sync", DURING_SYNC, 1, FOUR_ROWS CLEANUP, 4, SUCCESS},
    {"queue allocation failed", NO_QUEUE, 0, "queue ", 0, "no queue; disabled"},
    {"task creation failed", NO_TASK, 0, START "discard ", 0, "no worker; disabled"},
    {"initial timeout", NORMAL, 0, FIRST "exit ", 0, "no usable heartbeat; storage untouched"},
    {"timeout after row 1", NORMAL, 1, ONE_ROW "next " CLEANUP, 1, FAILED(1)},
    {"timeout after row 2", NORMAL, 2, ONE_ROW NEXT_ROW "next " CLEANUP, 2, FAILED(2)},
    {"timeout after row 3", NORMAL, 3, ONE_ROW NEXT_ROW NEXT_ROW "next " CLEANUP, 3, FAILED(3)},
    {"supply unavailable", NO_RAIL, 1, FIRST "rail " FINISH, 0, FAILED(0)},
    {"SPI initialization failed", NO_BUS, 1, FIRST "rail spi " FINISH, 0, FAILED(0)},
    {"no card", NO_CARD, 1, MOUNT "release " FINISH, 0, FAILED(0)},
    {"failed mount with card pointer", MOUNT_FAIL, 1, MOUNT "release " FINISH, 0, FAILED(0)},
    {"existing file", COLLISION, 1, OPEN_FILE "unmount release " FINISH, 0, FAILED(0)},
    {"header write failed", HEADER_WRITE, 4, OPEN_FILE "write " CLEANUP, 0, FAILED(0)},
    {"header sync failed", HEADER_SYNC, 4, OPEN_FILE RECORD CLEANUP, 0, FAILED(0)},
    {"row write failed", ROW_WRITE, 4, ONE_ROW "next write " CLEANUP, 1, FAILED(1)},
    {"zero bytes written", ZERO_WRITE, 4, ONE_ROW "next write " CLEANUP, 1, FAILED(1)},
    {"short row then error", PARTIAL_ERROR, 4, ONE_ROW "next write write " CLEANUP, 1, FAILED(1)},
    {"row sync failed", ROW_SYNC, 4, ONE_ROW NEXT_ROW CLEANUP, 1, FAILED(1)},
    {"close failed", CLOSE_FAIL, 4, FOUR_ROWS CLEANUP, 4, FAILED(4)},
    {"unmount failed", UNMOUNT_FAIL, 4, FOUR_ROWS CLEANUP, 4, FAILED(4)},
    {"SPI release failed", RELEASE_FAIL, 4, FOUR_ROWS CLEANUP, 4, FAILED(4)}
};

static void reset_fixture(enum injection inject, const char *calls)
{
    /* Fresh simulated boot, including the private producer state. */
    memset(&f, 0, sizeof(f));
    f.inject = inject;
    f.remaining = calls;
    s_rows = NULL;
    s_io_rail = NULL;
    s_seen_first = false;
    s_last_ms = 0;
    s_offered = 0;
    s_status = (sd_csv_status_t){0};
    s_started = false;
    check_status(SD_CSV_ERROR_UNKNOWN, 0);
    errno = 0;
}

/* Check the file helpers' return values directly as well as their effect
 * on the worker below. A truncated name must never reach open(). */
static void check_open_results(void)
{
    char path[32];
    reset_fixture(NORMAL, "random ");
    assert(open_new_csv(path, 8) == -1 && !*f.remaining);
    reset_fixture(COLLISION, "random open ");
    assert(open_new_csv(path, sizeof(path)) == -1 && errno == EEXIST && !*f.remaining);
    reset_fixture(NORMAL, "random open ");
    assert(open_new_csv(path, sizeof(path)) == FAKE_FD && !*f.remaining);
}

static void check_sync_results(void)
{
    const size_t len = strlen(records[0]);
    reset_fixture(HEADER_WRITE, "write ");
    assert(!write_sync(FAKE_FD, records[0], len) && !*f.remaining);
    reset_fixture(HEADER_SYNC, RECORD);
    assert(!write_sync(FAKE_FD, records[0], len) && !*f.remaining);
    reset_fixture(SHORT_WRITES, SHORT_RECORD);
    assert(write_sync(FAKE_FD, records[0], len) && !*f.remaining);
}

static void run_case(const struct scenario *test)
{
    reset_fixture(test->inject, test->calls);
    f.expected_terminal = strcmp(test->last_message, SUCCESS) == 0 ?
                          SD_CSV_COMPLETE : SD_CSV_ERROR_UNKNOWN;
    sd_csv_bench_start();
    if (test->inject == NO_QUEUE || test->inject == NO_TASK) {
        assert(!s_rows && !f.worker);
    } else if (test->inject == IMMEDIATE) {
        assert(f.terminated && f.sends == 4);
    } else {
        assert(f.worker && s_rows == &f.queue);
        check_status(SD_CSV_WAITING, 0);
        sd_csv_bench_start();
        check_status(SD_CSV_WAITING, 0);
        offer(-1);
        offer(0);
        offer(1000000);  /* First valid observation is skipped. */
        assert(f.sends == 0);
        if (test->inject == FULL_ONCE) {
            offer(2000000);
            assert(f.sends == 1 && f.queue.count == 0 && s_offered == 0);
        }
        for (unsigned i = 0; i < test->initial_rows; ++i) {
            offer(samples[i]);
            if (test->inject == DUPLICATES) {
                offer(samples[i]);
                offer(samples[i] - 1000);
                offer(samples[i] + 1); /* Later, but still the same CSV millisecond. */
            }
        }
        if (test->initial_rows == 4) {
            offer(150000000);
        }
        assert(f.sends == test->initial_rows + (test->inject == FULL_ONCE ? 1U : 0U));
        assert(f.queue.count == test->initial_rows && s_offered == test->initial_rows);
        check_status(SD_CSV_WAITING, 0);
        f.worker(NULL);
        assert(f.terminated);
    }
    /* The queue can outlive the worker. Late offers must never restart it
     * or perform more I/O, even after a timeout with capacity remaining. */
    check_status(f.expected_terminal, test->synced_rows);
    sd_csv_bench_start();
    check_status(f.expected_terminal, test->synced_rows);
    offer(180000000);
    offer(210000000);
    check_status(f.expected_terminal, test->synced_rows);
    assert(f.remaining[0] == '\0');
    assert(f.row_logs == test->synced_rows);
    char expected[160];
    snprintf(expected, sizeof(expected), "SD CSV BENCH: %s", test->last_message);
    assert(strcmp(f.last_log, expected) == 0);
    if (test->inject == IMMEDIATE) {
        /* Simulate the next boot in this case, independent of test order. */
        reset_fixture(NORMAL, FIRST "exit ");
        f.expected_terminal = SD_CSV_ERROR_UNKNOWN;
        sd_csv_bench_start();
        assert(f.worker);
        check_status(SD_CSV_WAITING, 0);
        f.worker(NULL);
        assert(f.terminated && !*f.remaining);
        check_status(SD_CSV_ERROR_UNKNOWN, 0);
    }
}

int main(void)
{
    /* Inspect the real static initializer before any fixture resets it. */
    check_status(SD_CSV_ERROR_UNKNOWN, 0);
    puts("Running open_new_csv return checks");
    check_open_results();
    puts("Running write_sync return checks");
    check_sync_results();
    const size_t count = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < count; ++i) {
        printf("Running %s\n", cases[i].name);
        fflush(stdout);
        run_case(&cases[i]);
    }
    printf("PASS: %zu SD worker cases and 2 file helper cases\n", count);
    return 0;
}

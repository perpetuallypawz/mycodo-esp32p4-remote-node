#pragma once
#include <stdbool.h>
#include <stdint.h>

enum { SD_CSV_ROW_LIMIT = 4 };

typedef enum {
    SD_CSV_ERROR_UNKNOWN = 0,  /* Also the initial value before startup. */
    SD_CSV_DISABLED,
    SD_CSV_WAITING,
    SD_CSV_WRITING,
    SD_CSV_CLEANUP,
    SD_CSV_COMPLETE
} sd_csv_phase_t;

typedef struct {
    sd_csv_phase_t phase;
    unsigned synced_rows;
} sd_csv_status_t;

/* This applies only to the SD bench. Never remove a powered card. */
static inline bool sd_csv_ready_for_power_down(sd_csv_status_t status)
{
    return status.phase == SD_CSV_COMPLETE && status.synced_rows == SD_CSV_ROW_LIMIT;
}

#if defined(MYCODO_BENCH_SD_CSV)
sd_csv_status_t sd_csv_bench_status(void);
void sd_csv_bench_start(void);
void sd_csv_bench_offer(int64_t queued_us);
#else
static inline sd_csv_status_t sd_csv_bench_status(void)
{
    return (sd_csv_status_t){SD_CSV_DISABLED, 0};
}
#endif

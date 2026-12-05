#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HEARTBEAT_BENCH_STALE_US INT64_C(90000000)

/* This classifies a local QoS-0 publish return, not a Mycodo receipt. */
typedef enum {
    HEARTBEAT_UNAVAILABLE,
    HEARTBEAT_WAITING,
    HEARTBEAT_RECENT,
    HEARTBEAT_STALE
} heartbeat_freshness_t;

static inline heartbeat_freshness_t heartbeat_freshness(bool link_ready,
        bool has_heartbeat, int64_t heartbeat_us, int64_t now_us)
{
    if (!link_ready) {
        return HEARTBEAT_UNAVAILABLE;
    }
    if (!has_heartbeat || heartbeat_us < 0 || now_us < heartbeat_us) {
        return HEARTBEAT_WAITING;
    }
    return (now_us - heartbeat_us >= HEARTBEAT_BENCH_STALE_US) ?
            HEARTBEAT_STALE : HEARTBEAT_RECENT;
}

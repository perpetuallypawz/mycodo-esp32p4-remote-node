#include "heartbeat_freshness.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Synthetic timestamps only: no board, network or sensor is required. */
    assert(heartbeat_freshness(false, false, 0, 0) == HEARTBEAT_UNAVAILABLE);
    assert(heartbeat_freshness(true, false, 0, 0) == HEARTBEAT_WAITING);
    assert(heartbeat_freshness(true, true, 0, 0) == HEARTBEAT_RECENT);
    assert(heartbeat_freshness(true, true, 0, 89999999) == HEARTBEAT_RECENT);
    assert(heartbeat_freshness(true, true, 0, 90000000) == HEARTBEAT_STALE);
    assert(heartbeat_freshness(true, true, 0, 90000001) == HEARTBEAT_STALE);
    assert(heartbeat_freshness(false, true, 0, 100000000) == HEARTBEAT_UNAVAILABLE);
    assert(heartbeat_freshness(true, false, 0, 110000000) == HEARTBEAT_WAITING);
    assert(heartbeat_freshness(true, true, 111000000, 111000000) == HEARTBEAT_RECENT);
    assert(heartbeat_freshness(true, true, 111000000, 110999999) == HEARTBEAT_WAITING);
    assert(heartbeat_freshness(true, true, -1, 0) == HEARTBEAT_WAITING);
    assert(heartbeat_freshness(true, true, 0, INT64_MAX) == HEARTBEAT_STALE);
    puts("PASS: 12 synthetic heartbeat freshness checks");
    return 0;
}

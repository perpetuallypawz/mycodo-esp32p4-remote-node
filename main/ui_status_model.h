#pragma once

#include "app_state.h"
#include <inttypes.h>
#include <stdio.h>

typedef enum { UI_LINK_NEUTRAL, UI_LINK_GOOD, UI_LINK_WARN } ui_link_tone_t;
typedef struct { const char *text; ui_link_tone_t tone; } ui_link_label_t;

static inline bool ui_status_wifi_ready(app_network_state_t network)
{
    return network == APP_NETWORK_WIFI_CONNECTED || network == APP_NETWORK_MQTT_CONNECTED;
}

static inline ui_link_label_t ui_status_wifi(app_network_state_t network)
{
    if (ui_status_wifi_ready(network)) {
        return (ui_link_label_t){"Connected", UI_LINK_GOOD};
    }
    switch (network) {
    case APP_NETWORK_WIFI_STARTING: return (ui_link_label_t){"Starting", UI_LINK_NEUTRAL};
    case APP_NETWORK_WIFI_CONNECTING: return (ui_link_label_t){"Connecting", UI_LINK_NEUTRAL};
    case APP_NETWORK_WIFI_FAILED: return (ui_link_label_t){"Failed", UI_LINK_WARN};
    case APP_NETWORK_DISCONNECTED:
    default: return (ui_link_label_t){"Not connected", UI_LINK_WARN};
    }
}

static inline ui_link_label_t ui_status_mqtt(app_network_state_t network, app_mqtt_state_t mqtt)
{
    if (mqtt == APP_MQTT_DISABLED) {
        return (ui_link_label_t){"Disabled", UI_LINK_NEUTRAL};
    }
    /* Wi-Fi loss must override a cached MQTT-connected flag. */
    if (!ui_status_wifi_ready(network)) {
        return (ui_link_label_t){"Waiting for Wi-Fi", UI_LINK_NEUTRAL};
    }
    switch (mqtt) {
    case APP_MQTT_CONNECTED: return (ui_link_label_t){"Connected", UI_LINK_GOOD};
    case APP_MQTT_CONNECTING: return (ui_link_label_t){"Connecting", UI_LINK_NEUTRAL};
    case APP_MQTT_FAILED: return (ui_link_label_t){"Failed", UI_LINK_WARN};
    case APP_MQTT_WAITING_FOR_WIFI:
    default: return (ui_link_label_t){"Waiting for broker", UI_LINK_NEUTRAL};
    }
}

static inline void ui_status_format_uptime(uint64_t seconds, char *out, size_t capacity)
{
    snprintf(out, capacity, "%" PRIu64 "h %02u:%02u", seconds / 3600U,
             (unsigned)(seconds / 60U % 60U), (unsigned)(seconds % 60U));
}

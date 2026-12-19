#ifdef NDEBUG
#error UI status tests require assertions
#endif
#define MYCODO_BENCH_SD_CSV 1
#include "ui_status_model.h"

#include <assert.h>
#include <string.h>
#include <limits.h>

static size_t check_sd_labels(void)
{
    const char *uncertain = "SD uncertain - keep card inserted";
    const struct {
        sd_csv_status_t status;
        const char *text;
        ui_link_tone_t tone;
    } cases[] = {
        {{SD_CSV_DISABLED, 0}, "SD bench disabled", UI_LINK_NEUTRAL},
        {{SD_CSV_WAITING, 0}, "SD waiting for heartbeat", UI_LINK_NEUTRAL},
        {{SD_CSV_WRITING, 0}, "SD writing - 0/4 synced", UI_LINK_NEUTRAL},
        {{SD_CSV_WRITING, 1}, "SD writing - 1/4 synced", UI_LINK_NEUTRAL},
        {{SD_CSV_WRITING, 2}, "SD writing - 2/4 synced", UI_LINK_NEUTRAL},
        {{SD_CSV_WRITING, 3}, "SD writing - 3/4 synced", UI_LINK_NEUTRAL},
        {{SD_CSV_WRITING, 4}, "SD writing - 4/4 synced", UI_LINK_NEUTRAL},
        {{SD_CSV_CLEANUP, 0}, "SD cleanup - keep card inserted", UI_LINK_NEUTRAL},
        {{SD_CSV_CLEANUP, 4}, "SD cleanup - keep card inserted", UI_LINK_NEUTRAL},
        {{SD_CSV_COMPLETE, 4}, "SD complete - power off before removal", UI_LINK_GOOD},
        {{SD_CSV_ERROR_UNKNOWN, 0}, uncertain, UI_LINK_WARN},
        {{SD_CSV_ERROR_UNKNOWN, 4}, uncertain, UI_LINK_WARN},
        {{SD_CSV_DISABLED, 4}, uncertain, UI_LINK_WARN},
        {{SD_CSV_WAITING, 1}, uncertain, UI_LINK_WARN},
        {{SD_CSV_WRITING, 5}, uncertain, UI_LINK_WARN},
        {{SD_CSV_CLEANUP, UINT_MAX}, uncertain, UI_LINK_WARN},
        {{SD_CSV_COMPLETE, 0}, uncertain, UI_LINK_WARN},
        {{SD_CSV_COMPLETE, 3}, uncertain, UI_LINK_WARN},
        {{SD_CSV_COMPLETE, 5}, uncertain, UI_LINK_WARN},
        {{SD_CSV_COMPLETE, UINT_MAX}, uncertain, UI_LINK_WARN},
        {{(sd_csv_phase_t)99, 4}, uncertain, UI_LINK_WARN}
    };
    const size_t count = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < count; ++i) {
        const ui_link_label_t label = ui_status_sd(cases[i].status);
        assert(strcmp(label.text, cases[i].text) == 0);
        assert(label.tone == cases[i].tone);
        assert(sd_csv_ready_for_power_down(cases[i].status) == (cases[i].tone == UI_LINK_GOOD));
    }
    return count;
}

int main(void)
{
    const char *wifi[] = {"Not connected", "Starting", "Connecting", "Connected", "Connected", "Failed"};
    for (unsigned i = 0; i < sizeof(wifi) / sizeof(*wifi); i++) {
        assert(strcmp(ui_status_wifi((app_network_state_t)i).text, wifi[i]) == 0);
    }
    for (int i = APP_MQTT_WAITING_FOR_WIFI; i <= APP_MQTT_FAILED; i++) {
        assert(strcmp(ui_status_mqtt(APP_NETWORK_DISCONNECTED, (app_mqtt_state_t)i).text, "Waiting for Wi-Fi") == 0);
    }
    assert(strcmp(ui_status_mqtt(APP_NETWORK_WIFI_FAILED, APP_MQTT_CONNECTED).text, "Waiting for Wi-Fi") == 0);
    assert(ui_status_mqtt(APP_NETWORK_WIFI_CONNECTED, APP_MQTT_CONNECTED).tone == UI_LINK_GOOD);
    assert(ui_status_mqtt(APP_NETWORK_WIFI_CONNECTED, APP_MQTT_FAILED).tone == UI_LINK_WARN);
    assert(strcmp(ui_status_mqtt(APP_NETWORK_WIFI_CONNECTED, APP_MQTT_DISABLED).text, "Disabled") == 0);
    assert(strcmp(ui_status_mqtt(APP_NETWORK_WIFI_CONNECTED, APP_MQTT_CONNECTING).text, "Connecting") == 0);
    assert(strcmp(ui_status_mqtt(APP_NETWORK_WIFI_CONNECTED, APP_MQTT_WAITING_FOR_WIFI).text, "Waiting for broker") == 0);

    char value[32];
    ui_status_format_uptime(0, value, sizeof(value));
    assert(strcmp(value, "0h 00:00") == 0);
    ui_status_format_uptime(3661, value, sizeof(value));
    assert(strcmp(value, "1h 01:01") == 0);
    ui_status_format_uptime(UINT64_C(90061), value, sizeof(value));
    assert(strcmp(value, "25h 01:01") == 0);
    puts("PASS: 19 checks for Wi-Fi, MQTT and uptime presentation");
    const size_t sd_count = check_sd_labels();
    printf("PASS: %zu SD status presentation cases\n", sd_count);
    return 0;
}

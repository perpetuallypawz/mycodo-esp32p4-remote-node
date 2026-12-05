#include "ui_status_model.h"

#include <assert.h>
#include <string.h>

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
    return 0;
}

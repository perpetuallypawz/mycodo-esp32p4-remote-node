/* Build this file alone with tests/host_stubs and main on the include path.
 * Including both implementations lets us inspect private runtime snapshots
 * without adding test hooks to the firmware. No network or hardware is used.
 */
#ifdef NDEBUG
#error MQTT session tests require assertions
#endif

#include <assert.h>
#include "heartbeat_freshness.h"
#include "ui_status_model.h"
#include "../main/app_state.c"
#include "../main/mqtt_manager.c"

static app_state_t app;
static int64_t now_us;
static int heartbeat_result;
static unsigned attempts;
static void (*during_publish)(void);

int64_t esp_timer_get_time(void)
{
    return now_us;
}

TickType_t xTaskGetTickCount(void)
{
    return (TickType_t)(now_us / 1000);
}

int esp_mqtt_client_publish(esp_mqtt_client_handle_t client, const char *topic,
        const char *payload, int length, int qos, int retain)
{
    assert(client == s_client && payload && length == 0);
    if (strcmp(topic, "mycodo/remote/remote-node-01/heartbeat") != 0) {
        return qos == 0 ? 0 : 1;
    }

    assert(qos == 0 && retain == 0);
    ++attempts;
    /* Save this call's result before a nested connect can publish again. */
    const int result = heartbeat_result;
    if (during_publish) {
        void (*inject)(void) = during_publish;
        during_publish = NULL;
        inject();
    }
    return result;
}

static void emit_event(esp_mqtt_event_id_t id)
{
    esp_mqtt_event_t event = {.msg_id = 1};
    assert(s_client && s_client->handler);
    s_client->handler(s_client->arg, "host", id, &event);
}

static void connect_with(int result)
{
    const unsigned before = attempts;
    heartbeat_result = result;
    emit_event(MQTT_EVENT_CONNECTED);
    assert(attempts == before + 1);
}

static void check_runtime(heartbeat_freshness_t expected, int64_t timestamp)
{
    mqtt_manager_runtime_t runtime;
    mqtt_manager_runtime_copy(&runtime);
    const bool connected = expected != HEARTBEAT_UNAVAILABLE;
    assert(runtime.connected == connected);
    assert(runtime.mqtt_state == (connected ? APP_MQTT_CONNECTED : APP_MQTT_CONNECTING));
    assert(runtime.heartbeat_queued == (timestamp != 0));
    assert(runtime.heartbeat_queued_us == timestamp);
    assert(heartbeat_freshness(runtime.connected, runtime.heartbeat_queued,
            runtime.heartbeat_queued_us, now_us) == expected);
}

static void check_synced(heartbeat_freshness_t expected, int64_t timestamp)
{
    check_runtime(expected, timestamp);
    assert(app.mqtt_state == (expected == HEARTBEAT_UNAVAILABLE ?
            APP_MQTT_CONNECTING : APP_MQTT_CONNECTED));
    /* All successful publishes in this fixture occur at nonzero times. */
    assert(app.heartbeat_queued_this_session == (timestamp != 0));
    assert(app.last_heartbeat_queued_us == timestamp);
    assert(heartbeat_freshness(ui_status_wifi_ready(app.network_state) &&
            app.mqtt_state == APP_MQTT_CONNECTED, app.heartbeat_queued_this_session,
            app.last_heartbeat_queued_us, now_us) == expected);
}

static void sync_and_check(heartbeat_freshness_t expected, int64_t timestamp)
{
    check_runtime(expected, timestamp);
    /* A periodic attempt may be due on the very first sync after connect.
     * Fail it so it cannot conceal missing or incorrectly retained evidence. */
    heartbeat_result = -1;
    assert(mqtt_manager_sync_state(&app) == ESP_OK);
    check_synced(expected, timestamp);
}

static void periodic_attempt(int result)
{
    const unsigned before = attempts;
    now_us += 30000000;
    heartbeat_result = result;
    assert(mqtt_manager_sync_state(&app) == ESP_OK);
    assert(attempts == before + 1);
}

/* Start each case with a fresh client and a synchronized Recent heartbeat.
 * Use the manager's ordinary Wi-Fi stop/start path between cases. */
static void start_recent(void)
{
    app_state_init(&app);
    assert(mqtt_manager_sync_state(&app) == ESP_OK);
    app.network_state = APP_NETWORK_WIFI_CONNECTED;
    assert(mqtt_manager_sync_state(&app) == ESP_OK);
    now_us += 1000000;
    connect_with(0);
    sync_and_check(HEARTBEAT_RECENT, now_us);
}

static void lose_session(esp_mqtt_event_id_t id)
{
    const uint32_t epoch = s_runtime.session_epoch;
    emit_event(id);
    assert(s_runtime.session_epoch != epoch);
    sync_and_check(HEARTBEAT_UNAVAILABLE, 0);
}

static void reconnect_waiting(void)
{
    lose_session(MQTT_EVENT_DISCONNECTED);
    const uint32_t epoch = s_runtime.session_epoch;
    now_us += 1000000;
    connect_with(-1);
    assert(s_runtime.session_epoch != epoch);
    sync_and_check(HEARTBEAT_WAITING, 0);
}

static void test_disconnect(void)
{
    lose_session(MQTT_EVENT_DISCONNECTED);
}

static void test_error(void)
{
    lose_session(MQTT_EVENT_ERROR);
}

static void test_reconnect(void)
{
    reconnect_waiting();
    periodic_attempt(-1);
    check_synced(HEARTBEAT_WAITING, 0);
    periodic_attempt(0);
    check_synced(HEARTBEAT_RECENT, now_us);
}

static void test_published_waiting(void)
{
    reconnect_waiting();
    now_us += 1000000;
    emit_event(MQTT_EVENT_PUBLISHED);
    sync_and_check(HEARTBEAT_WAITING, 0);
}

/* Inject events while the old heartbeat is still inside the client call.
 * Keep the new publish and the old return at distinct times. */
static void disconnect_in_flight(void)
{
    emit_event(MQTT_EVENT_DISCONNECTED);
    check_runtime(HEARTBEAT_UNAVAILABLE, 0);
}

static void reconnect_in_flight(int result)
{
    disconnect_in_flight();
    now_us += 1000000;
    connect_with(result);
    now_us += 1000000;
}

static void reconnect_without_success(void)
{
    reconnect_in_flight(-1);
}

static void reconnect_with_success(void)
{
    reconnect_in_flight(0);
}

static void finish_old_publish(void (*inject)(void))
{
    during_publish = inject;
    heartbeat_result = 0;
    now_us += 30000000;
    assert(mqtt_manager_sync_state(&app) == ESP_OK);
    assert(during_publish == NULL);
}

static void test_late_disconnected(void)
{
    finish_old_publish(disconnect_in_flight);
    check_synced(HEARTBEAT_UNAVAILABLE, 0);
}

static void test_late_waiting(void)
{
    finish_old_publish(reconnect_without_success);
    check_synced(HEARTBEAT_WAITING, 0);
}

static void test_late_recent(void)
{
    finish_old_publish(reconnect_with_success);
    check_synced(HEARTBEAT_RECENT, now_us - 1000000);
}

static void test_failed_publish(void)
{
    const int64_t original = now_us;
    periodic_attempt(-1);
    check_synced(HEARTBEAT_RECENT, original);
}

static void test_stale_recovery(void)
{
    const int64_t original = now_us;
    now_us = original + 89999999;
    sync_and_check(HEARTBEAT_RECENT, original);
    now_us = original + 90000000;
    sync_and_check(HEARTBEAT_STALE, original);
    ++now_us;
    sync_and_check(HEARTBEAT_STALE, original);
    periodic_attempt(-1);
    check_synced(HEARTBEAT_STALE, original);
    periodic_attempt(0);
    check_synced(HEARTBEAT_RECENT, now_us);
}

static void test_published_stale(void)
{
    const int64_t original = now_us;
    now_us += 90000000;
    sync_and_check(HEARTBEAT_STALE, original);
    now_us += 1000000;
    emit_event(MQTT_EVENT_PUBLISHED);
    sync_and_check(HEARTBEAT_STALE, original);
}

int main(void)
{
    const struct { const char *name; void (*run)(void); } cases[] = {
        {"disconnect clears freshness", test_disconnect},
        {"error clears freshness", test_error},
        {"reconnect waits through failures until return 0", test_reconnect},
        {"PUBLISHED cannot end Waiting", test_published_waiting},
        {"late success after disconnect", test_late_disconnected},
        {"late success while new session waits", test_late_waiting},
        {"late success cannot replace new timestamp", test_late_recent},
        {"failed publish preserves timestamp", test_failed_publish},
        {"90-second boundary, failure and recovery", test_stale_recovery},
        {"PUBLISHED cannot clear Stale", test_published_stale},
    };
    assert(mqtt_manager_init(&app) == ESP_OK);
    const size_t count = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < count; ++i) {
        printf("Running %s\n", cases[i].name);
        fflush(stdout);
        start_recent();
        cases[i].run();
    }
    printf("PASS: %zu offline MQTT session cases\n", count);
    return 0;
}

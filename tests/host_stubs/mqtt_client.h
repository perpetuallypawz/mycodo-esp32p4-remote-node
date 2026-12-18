#pragma once

#include "esp_err.h"
#include "esp_event.h"

/* Only the fields used by mqtt_manager.c are needed for this in-memory client. */
typedef enum {
    MQTT_EVENT_CONNECTED, MQTT_EVENT_DISCONNECTED, MQTT_EVENT_SUBSCRIBED,
    MQTT_EVENT_UNSUBSCRIBED, MQTT_EVENT_PUBLISHED, MQTT_EVENT_DATA, MQTT_EVENT_ERROR
} esp_mqtt_event_id_t;

enum { MQTT_TRANSPORT_OVER_TCP = 1, MQTT_ERROR_TYPE_TCP_TRANSPORT = 1 };

typedef struct {
    int msg_id, topic_len, data_len, current_data_offset, total_data_len;
    const char *topic;
    struct {
        int error_type, esp_tls_last_esp_err, esp_tls_stack_err, esp_transport_sock_errno;
    } *error_handle;
} esp_mqtt_event_t, *esp_mqtt_event_handle_t;

typedef struct {
    struct {
        struct { const char *hostname; int transport, port; } address;
    } broker;
    struct {
        const char *client_id, *username;
        struct { const char *password; } authentication;
    } credentials;
    struct {
        int keepalive;
        struct { const char *topic, *msg; int qos, retain; } last_will;
    } session;
    struct { int reconnect_timeout_ms, timeout_ms; } network;
} esp_mqtt_client_config_t;

typedef struct {
    esp_event_handler_t handler;
    void *arg;
} host_mqtt_client_t, *esp_mqtt_client_handle_t;

static inline esp_mqtt_client_handle_t esp_mqtt_client_init(const esp_mqtt_client_config_t *config)
{
    static host_mqtt_client_t client;
    (void)config;
    client = (host_mqtt_client_t){0};
    return &client;
}

static inline esp_err_t esp_mqtt_client_register_event(esp_mqtt_client_handle_t client,
        int id, esp_event_handler_t handler, void *arg)
{
    (void)id;
    client->handler = handler;
    client->arg = arg;
    return ESP_OK;
}

static inline esp_err_t esp_mqtt_client_start(esp_mqtt_client_handle_t client)
{
    return client && client->handler ? ESP_OK : ESP_FAIL;
}

static inline esp_err_t esp_mqtt_client_stop(esp_mqtt_client_handle_t client)
{
    return client ? ESP_OK : ESP_FAIL;
}

static inline esp_err_t esp_mqtt_client_destroy(esp_mqtt_client_handle_t client)
{
    client->handler = 0;
    client->arg = 0;
    return ESP_OK;
}

static inline int esp_mqtt_client_subscribe(esp_mqtt_client_handle_t client,
        const char *topic, int qos)
{
    (void)client;
    (void)topic;
    (void)qos;
    return 1;
}

int esp_mqtt_client_publish(esp_mqtt_client_handle_t client, const char *topic,
        const char *payload, int length, int qos, int retain);

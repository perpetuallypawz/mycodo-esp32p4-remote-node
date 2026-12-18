#pragma once

/* Public host-only inputs. A non-placeholder name exercises client startup. */
#define CONFIG_APP_MQTT_BROKER_HOST "offline.invalid"
#define CONFIG_APP_MQTT_BROKER_PORT 1883
#define CONFIG_APP_MQTT_USERNAME ""
#define CONFIG_APP_MQTT_PASSWORD ""
#define CONFIG_APP_MQTT_BASE_TOPIC_ROOT "mycodo/remote"
#define CONFIG_APP_MQTT_HEARTBEAT_INTERVAL_SECONDS 30

# Mycodo ESP32-P4 Remote HMI Node

An ESP-IDF firmware project for the **Waveshare ESP32-P4-WIFI6-Touch-LCD-7B**, designed as a remote touchscreen node for a Raspberry Pi 4B running Mycodo and Mosquitto. The project is moving from a working monitoring prototype toward environmental sensing and safe automation.

**Status as of December 18, 2026:** Wi-Fi, MQTT heartbeat delivery and read-only LCD status are implemented. [PR #8](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/8) and [PR #9](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/9) are merged. The optional microSD bench test is available in source, **disabled by default**. The integrated firmware has not been tested on the board.

## What works today

| Capability | Evidence and status |
| --- | --- |
| 7-inch LCD and touch initialization | Boot/display milestone verified on physical hardware; read-only status screen implemented. No interactive controls yet. |
| Hosted Wi-Fi | ESP32-C6 companion over SDIO; connection demonstrated on the privately configured bench. |
| MQTT | Status, uptime heartbeat, placeholder telemetry and simulated command acknowledgements implemented. |
| Mycodo logging | Fresh ESP32 uptime readings independently confirmed in the Mycodo database on the December 4–5 bench. |
| Heartbeat freshness | LCD shows Wi-Fi, MQTT, uptime and local heartbeat age; goes Stale at 90 seconds. New MQTT sessions clear prior age. |
| Optional microSD bench | Earlier standalone app saved four uptime rows and unmounted; integrated PR #9 passed both build modes, but has not run on the board. |
| Environmental sensor drivers, real output control, continuous CSV logging | Not implemented in this ESP32 firmware. |

<a id="3-raspberry-pi-4b--mycodo-connection-overview"></a>

## Raspberry Pi 4B + Mycodo connection overview

```text
Waveshare ESP32-P4 touchscreen
  LCD status | uptime | hosted ESP32-C6 Wi-Fi
                    |
                    | MQTT (local network)
                    v
Raspberry Pi 4B: Mosquitto + Mycodo
  Measurement database | dashboards | automation engine
```

Mycodo belongs on the Raspberry Pi, **not on the ESP32**. The Pi stores confirmed measurements in its database; the ESP32 is a remote display and future sensing/control node. Separate Pi-hosted or cloud-connected sensor integrations may feed Mycodo without using this ESP32 firmware. Their deployment scripts, private server configuration and live dashboards are not distributed by this repository.

| Hardware / software | Baseline |
| --- | --- |
| Target | ESP32-P4; documented bench silicon v1.3 |
| Display | Waveshare 7B, 1024 × 600, MIPI DSI, LVGL |
| Wireless | ESP32-C6 via ESP-HOSTED / Wi-Fi Remote, 4-bit SDIO |
| Flash | 32 MB; single factory application partition at `0x10000`, size `0x1FF0000` |
| Build toolchain | ESP-IDF 5.5.4; managed dependencies pinned by [dependencies.lock](dependencies.lock) |
| Server | Raspberry Pi 4B; Mycodo and local Mosquitto |

See [Architecture](docs/ARCHITECTURE.md) and [Mycodo MQTT Setup](docs/mycodo_mqtt_setup.md) for the roles and commissioning procedure.

## Verified milestones

| Date (Arizona) | Milestone |
| --- | --- |
| Dec. 4 | Privately configured board published periodic uptimes approximately 30 seconds apart; Mycodo saved them. Separate board-power and LCD heartbeat-pause tests recovered from stale readings. |
| Dec. 5 | Earlier private PR #8 app-only flash showed connected Wi-Fi/MQTT and Recent heartbeat; Mycodo saved two fresh readings 30 seconds apart. A separate standalone microSD app subsequently saved four uptime rows and unmounted cleanly. Owner confirmed no-card boot. |
| Dec. 15 | Public-placeholder LCD candidate: 1,935 build steps passed, along with 12 heartbeat, 19 status and eight static LCD checks. This image was never flashed. A fresh heartbeat-suite repeat on the published PR #8 head was not run. |
| Dec. 17 | PR #8 merged at [210b63a](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/commit/210b63a796407296d2249f0b6a322c55f2350f17). |
| Dec. 17 | PR #9 merged at [ca4a901](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/commit/ca4a901602699dbf8fb9a9e3bb6f3e9718efb4c7). Both public build modes passed (1,935 OFF; 1,936 ON). A private ON build from the merged baseline also passed 1,936 steps; not flashed. |

These are dated bench and build results, not a claim that the current checkout is commissioned on hardware. See [Project State](docs/PROJECT_STATE.md) for the evidence and [Changelog](docs/CHANGELOG.md) for history.

### Repeat the read-only heartbeat demo

On an already commissioned bench system:

1. On the LCD, look for Wi-Fi and MQTT **Connected**, and Heartbeat **Recent**.
2. In Mycodo, open **Live Measurements** and locate the bench ESP32 heartbeat input.
3. Observe two increasing uptime readings with fresh saved timestamps approximately 30 seconds apart.
4. Keep board-side queueing separate from database receipt; no interruption or hardware reset is required to demonstrate normal logging.

**Last queued** means the time since a successful local QoS 0 heartbeat publish call in the current MQTT session. It is not a broker acknowledgement or database receipt. A 90-second threshold classifies Stale; the display updates on the next refresh. The default heartbeat interval is 30 seconds. Configuring intervals at or above the threshold can produce Stale during normal operation. End-to-end reconnect validation is still outstanding.

**Sensor not connected** is a placeholder, not a hardware detection result.

## MQTT interface

Phase One uses the local broker and the stable node ID `remote-node-01`. Configure the root as `mycodo/remote`; the firmware appends the node ID.

| Topic suffix (under `mycodo/remote/remote-node-01/`) | Purpose |
| --- | --- |
| `status` | Connection status / retained Last Will (QoS 1) |
| `heartbeat` | Uptime / device health (QoS 0, 30 s default) |
| `telemetry` | Placeholder sensor values (QoS 0) |
| `event` | Simulation-only acknowledgement (QoS 0) |
| `log` | Optional diagnostic messages (QoS 0) |
| `cmd/#`, `config/#`, `control/#` | Incoming topics; no real actuator execution |

See [MQTT topics](config/mqtt_topics.md), [example payloads](examples/sample_mqtt_messages) and [Mycodo MQTT setup](docs/mycodo_mqtt_setup.md). The current MQTT transport is plain TCP for a trusted local network only; do not expose the broker directly to the internet. Validate account authentication, anonymous denial and topic permissions before commissioning a new node.

## Build the firmware

1. Install and activate [ESP-IDF 5.5.4 for ESP32-P4](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32p4/get-started/index.html).
2. Start in a fresh checkout of the intended commit. Verify the target is `esp32p4`, the ESP-IDF version and the dependency lockfile. [sdkconfig.defaults](sdkconfig.defaults) supplies the board-tested defaults; don't overwrite a working local configuration.
3. Follow the [isolated build recipe](docs/BUILD_AND_FLASH_NOTES.md#build-the-optional-microsd-test). A public-placeholder build is the safe first check; it does not require a connected board.

### Optional four-row microSD CSV bench

The normal build intentionally excludes the CSV worker, startup hooks and five direct bench dependencies. The explicit opt-in build records queued-heartbeat uptime (milliseconds), skipping the first observation and rejecting duplicate millisecond values. It creates a new file without overwriting, syncs each row, closes and unmounts only after a successful mount. It never automatically formats, remounts or retries. An interrupted run may leave a partial file. UTC is blank because the bench does not establish a trusted UTC clock; `mycodo_saved` stays `unverified`.

| Mode | Build configuration | Verified result |
| --- | --- | --- |
| OFF (default) | Clear the environment variable, omit the CMake option, fresh directory | 1,935/1,935 steps; worker absent |
| ON (opt-in) | Set `$env:MYCODO_BENCH_SD_CSV = 'ON'` and pass `-D MYCODO_BENCH_SD_CSV=ON` | 1,936/1,936 steps; worker and hooks linked |

ESP-IDF 5.5.4 resolves dependencies in a separate CMake process. The CMake option and environment must agree. Use separate fresh build directories and the full [documented PowerShell recipes](docs/BUILD_AND_FLASH_NOTES.md#build-the-optional-microsd-test), including separate sdkconfig files. This is a bounded test, **not** continuous environmental logging.

### Configure a private bench build

Use `idf.py menuconfig` in the intended local checkout and select **Mycodo Remote Node Configuration**. Use validated Wi-Fi and MQTT settings, the existing node identity, topic root `mycodo/remote` and 30-second heartbeat. Keep real settings in ignored local `sdkconfig`; do not publish configuration, logs or privately built binaries. Public defaults contain placeholders and do not connect to a real network.

### Flash or monitor only in a planned hardware session

Building does not flash the board. Confirm the board/port, current image, compatible partition layout, verified rollback artifact and card-preservation plan before authorizing any flash. Opening a USB-to-UART monitor can change reset/boot control signals; even a no-reset option does not guarantee passive operation. Do not remove a powered card, erase flash, or automatically format storage. Follow [Build and Flash Notes](docs/BUILD_AND_FLASH_NOTES.md) and [First Flash Checklist](docs/first_flash_checklist.md) for the approved maintenance procedure. The current integrated hardware test remains deferred; no new firmware deployment is implied by this README.

## Repository map

| Location | Purpose |
| --- | --- |
| [main/](main/) | Modular C firmware: UI, Wi-Fi, MQTT, application state and optional SD worker; sensor/control/storage/safety managers retain planned or stub responsibilities. |
| [config/](config/) | Public example configuration and MQTT topic contract. |
| [examples/](examples/) | Example MQTT messages. |
| [tests/](tests/) | Host checks of heartbeat and UI logic. |
| [sdkconfig.defaults](sdkconfig.defaults), [partitions.csv](partitions.csv), [dependencies.lock](dependencies.lock) | Board defaults, flash layout and locked build dependencies. |
| [docs/](docs/) | Setup, architecture, milestone evidence, decisions, build and recovery guidance. |

## Where to go next

- [Project State](docs/PROJECT_STATE.md): current source and validation boundaries.
- [Project Context](docs/PROJECT_CONTEXT.md) and [Architecture](docs/ARCHITECTURE.md): system design and historical context.
- [Mycodo MQTT Setup](docs/mycodo_mqtt_setup.md): Pi-side discovery and commissioning.
- [Decisions](docs/DECISIONS.md) and [Reconciliation Audit](docs/RECONCILIATION_AUDIT.md): approved design choices and historical conflicts.
- [Next Steps](docs/NEXT_STEPS.md): current work and deferred milestones.
- [Changelog](docs/CHANGELOG.md): dated changes.
- [Hardware Safety](docs/hardware_safety_notes.md): wiring and output precautions.
- [AGENTS.md](AGENTS.md): development and documentation workflow.

Next milestones are independent of each other: verify end-to-end MQTT reconnect behavior; plan integrated microSD hardware validation only in a separately approved maintenance session; keep laptop CSV readback deferred until requested; then design real sensor integration and safe actuator control. No stub acknowledgements or queued heartbeat prove physical control or saved sensor data.

Do not connect mains voltage directly to ESP32 GPIO. Use correctly rated and isolated hardware and a separately reviewed fail-safe design.


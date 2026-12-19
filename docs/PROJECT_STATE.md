# Project State

## Current merged baseline (2026-12-18)

[PR #14](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/14) merged at `872fa5903e28be1458a8690169258dc61d79469e`. Its final hosted checks passed 68/68 offline cases and 28/28 documentation fixtures. This baseline includes the SD worker tests. It predates the LCD status change below.

[PR #8](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/8) merged on December 17 at `210b63a796407296d2249f0b6a322c55f2350f17`.
[PR #9](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/9) merged on December 17 at `ca4a901602699dbf8fb9a9e3bb6f3e9718efb4c7` (tree `8d51e2a85e828524394b83a63df119bd990815b3`). These are the verified integration milestones, not deployment claims. The current firmware source includes the MQTT manager, LCD freshness and the opt-in microSD worker.

The private PR #9 ON image was built from the exact merged baseline with ESP-IDF 5.5.4, 1,936 steps passed, and image-header compatibility verified for the documented ESP32-P4 v1.3. It has not been flashed. A matching standalone rollback artifact and separate protected recovery backup were verified. Integrated board testing is deferred until a separate authorized maintenance session; current-boot card inactivity was not established. Laptop CSV readback and end-to-end MQTT reconnect validation remain separate deferred items.

## Local SD status follow-up (2026-12-18)

The opt-in bench now tracks progress and cleanup in RAM for one boot and displays the result beside the node ID. All four host suites compiled and linked locally with zero warnings. The 90 cases await execution. Firmware builds and display validation are pending. The existing PR #9 image and installed standalone firmware have no such indicator. **Hardware maintenance remains on hold.** The current card's activity is unknown.

## Integrated microSD follow-up (2026-12-17)

Commit `ebcb7ed` adds an optional microSD test, now merged via PR #9. Both [ESP-IDF 5.5.4 builds](BUILD_AND_FLASH_NOTES.md#build-the-optional-microsd-test)
passed with public placeholders. **The integrated firmware has never been tested on the board.**

The default build omits the test. When enabled, it records the board's uptime
in milliseconds when the board queues a heartbeat. It skips the first
observation, writes up to four distinct values to a new CSV and syncs each
row. It unmounts only after a successful mount. It never formats the card
or logs continuously. Each row marks `mycodo_saved` as `unverified`. Check
Mycodo's saved timestamps to confirm storage.

## Historical PR #8 review candidate (2026-12-15)

[PR #7](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/7)
merged into `main` at `db98f7bf` on December 14, Arizona time. This local
candidate keeps that README and combines the December 4 bench record with
the LCD changes from [PR #8](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/8)
at `8e9dbbe6`. This describes the pre-merge candidate; PR #8 is now merged as noted above.

The December 15 clean build, 31 host checks and eight static LCD checks
passed locally with public defaults. No hardware was tested on December 15
as part of this review.

The screen shows Wi-Fi, MQTT, uptime and **Sensor not connected**.
**Last queued** measures time since the board's last successful QoS 0
heartbeat publish call in this MQTT session. The heartbeat status changes
to **Stale** at 90 seconds. A new session clears the previous time.
[QoS 0 has no broker acknowledgement](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32p4/api-reference/protocols/mqtt.html#events).
Check Mycodo's saved timestamps to confirm database receipt.

## December 5, 2026 evidence (Arizona time)

- **Shareable build.** ESP-IDF 5.5.4 completed 1,935 steps with placeholder
  settings. All 31 host logic checks and eight static LCD text-fit checks
  passed. This build omitted the forced pause and was never flashed.
- **Private bench build.** The same PR #8 source, built with private settings,
  passed an app-only flash. The owner confirmed Wi-Fi and MQTT connected and
  **Heartbeat: Recent** on the LCD. Mycodo saved uptime at **4:26:49 AM**
  and **4:27:19 AM**, 30 seconds apart. The bootloader and partitions stayed
  unchanged. This test happened after the draft's original validation note.
- **Standalone microSD test.** A separate test app replaced the PR #8
  app that evening. The owner confirmed four uptime rows, a clean unmount
  and a successful boot without a card. Laptop CSV readback remains deferred.
  The bench records separately report continued Mycodo saves. A later
  supervised December 16 normal startup matched the standalone app's
  recorded build metadata and factory offset. This is boot identity evidence,
  not a full flash readback or confirmation of current card inactivity.

Sources for the December 4–5 tests include the owner's LCD confirmations,
the dated Sparky bench records and Mycodo Project Bible v0.7 (December 14),
sections 02.4, 05.4, 06.1–06.4 and 07.3. See the
[clean build record](BUILD_AND_FLASH_NOTES.md#clean-lcd-branch-build-esp-idf-554)
for the public configuration.

## Verified December 4, 2026 bench checkpoint (Arizona time)

- A privately configured Waveshare ESP32-P4 joined Wi-Fi and sent MQTT uptime
  heartbeats through the Raspberry Pi 4B. Mycodo **saved** fresh readings 30
  seconds apart. Uptime is device-health data, not an environmental reading.
- In a separate board-power outage test, a read-only checker using Mycodo's saved
  timestamps reported **Recent → Stale → Recent**. It detected stale data at
  91 seconds. After reconnection, Mycodo saved readings at 7:31:39 PM and
  7:32:09 PM. No persistent alert was installed.
- In a separate LCD test, the screen showed **Recent → Stale → Recent** during a
  controlled two-minute heartbeat pause while Wi-Fi and MQTT stayed connected.
  The normal app was restored, and Mycodo saved two fresh heartbeats afterward.
- This verifies the tested bench setup, **not** a fresh checkout of `main`. The
  LCD measures when the board last queued a heartbeat; Mycodo confirms what was
  saved. Sensor integration is deferred. Physical actuator control, broker
  restart, and production account and access rules were not validated here.

## Historical repository baseline (October 2, 2026)

The following branch and review descriptions are from the October audit.
They preserve the context for approvals A and B.

- Repository: `perpetuallypawz/mycodo-esp32p4-remote-node`.
- main: `6038a2114470bcd4fe170acde5c92e9ef0d08504`.
- MQTT implementation baseline: `aa18533cb7caf94af830689c0b00e5ee548f8f8a` on `feature/mqtt-manager`.
- Existing open review: https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/1.

The MQTT branch is four commits ahead of main. Do not recreate its MQTT manager.
Documentation reconciliation is recorded in PR 2 from
`reconcile/mqtt-project-state-2026-10-02` to `feature/mqtt-manager`, based on the MQTT
implementation baseline. Formal review passed and Ashley authorized that merge on
2026-10-02. PR 1 remains the later firmware path to main; PR 2 does not merge main.
Use current GitHub refs and the task handoff for final merge/branch SHAs. The SHAs above
are implementation audit snapshots, not a claim that a branch still has that HEAD.

## Approved scope from S06 and code-confirmed identity

- Pi 4B runs Mycodo and authoritative local Mosquitto; Phase One has no cloud bridge.
- ESP32-P4 Remote HMI Node has stable logical ID `remote-node-01`.
- CLOUDLAB 866 contains `martha-tent-01` inoculation and `martha-tent-02` pinning/fruiting.
- The separate test incubator and its climate-control equipment are excluded.
- C2: HMI actuator requests belong in Phase One. This is not implemented control.
- T6, S6, CLOUDRAY S6, THERMOFORGE T7, CLOUDFORGE T7, Tapo P316M and Kasa HS300
  are selected for Phase One; interfaces and chamber assignments are unverified.
- Relays, MOSFET output modules and CO2 pump are future hardware.
- SHT45, SHT41 validation, one DHT22, one DHT11 and optical moisture demonstrator
  are Phase One selections. Their node drivers are unimplemented.
- DS18B20, MH-Z19C and PMS5003 are future. Temtop P1 remains manual reference
  pending clarification of its intended data interface.
- CO2 is reserved and blocked until its sampling assembly is complete and validated.
  Keep 3/16 inch tubing; newer jar-lid tubing does not supersede that plan.
- Biological thresholds remain configurable/TBD. No physical actuator feedback yet.
- Mycodo 8.16.2 is user-reported, not live-verified by this audit.

## Implemented on the audited MQTT branch

- Display/boot screen; hosted Wi-Fi manager; private menuconfig settings.
- One MQTT client using root `mycodo/remote` plus node ID.
- Heartbeat `mycodo/remote/remote-node-01/heartbeat`, 30 seconds by default.
- Status and Last Will QoS 1 retained; heartbeat/telemetry/events/log QoS 0 non-retained.
- Inbound cmd/config/control topics generate simulation-only acknowledgements.
- Wi-Fi stops after five retries; MQTT reconnect timeout is five seconds while Wi-Fi is ready.
- Endpoint/SSID/IP/credential privacy in runtime logs, UI and published payloads.

## Limits of the October audit

No real sensor drivers, output execution, interactive touch controls, command expiry,
deduplication, physical feedback, independent critical queues or receiver stale timer.
The October audit did not verify a live network connection. The later, scoped bench verification is recorded above.
S01/S04 report Pi IP, broker runtime and open testing; these claims need current CLI evidence.
Passwords, SSIDs and broker endpoints remain private local configuration.
Approved account identifiers below are documented; actual credentials remain private.
Do not store a fixed live LAN address in the committed state register.

## Open choices and next checkpoint

A and B are approved below. P0–P3 versus P0–P4 remains unresolved; the four-tier
scheme is proposed. The 90-second threshold was used for the LCD and the
read-only Mycodo bench checker. A production freshness policy and deployed
monitor are still open.
A 250 ms deadline is unapproved and unproven. Exact ACL rules and listener binding
await inspection. Actuator interfaces, chamber mapping and Temtop data access are open.
Repository history reports KLAYERS hardware naming, while current project text and the
implemented display software use the Waveshare 7B BSP/name. Confirm the printed physical
board vendor/model before changing the canonical hardware label. The functional name
`ESP32-P4 Remote HMI Node` and logical ID `remote-node-01` remain stable either way.

For current work and deferred validation, follow [Next Steps](NEXT_STEPS.md). For separate broker
work, gather current read-only Pi evidence before planning any migration.
See RECONCILIATION_AUDIT.md and DECISIONS.md. Do not re-ask A–K.

Inventory backlog: add two December 2025 Midwest Grow Kits Mushroom Ecosphere 3.0
kits to the current tracker after locating it. No inventory spreadsheet was modified here.

## Approved A: MQTT security target (2026-10-02)

| Role | Approved username |
| --- | --- |
| ESP32-P4 HMI | `esp32_node01` |
| Mycodo application | `mycodo_app` |
| CLI diagnostics | `mqtt_test` |

Approved password database: `/etc/mosquitto/mycodo.passwd`.
Approved ACL: `/etc/mosquitto/mycodo.acl`.
These are canonical design targets. Their presence, loaded configuration, credentials,
permissions and successful authentication are not verified on the Pi.
Inspect and back up the existing configuration before a planned migration; preserve
working access until the approved targets pass tests. Approval does not authorize
overwriting an existing password database or prove an ACL has been installed.
No password or live broker address belongs in Git. Exact ACL rules and listener binding
remain to be reviewed after discovery; the diagnostic role is not automatically an admin.

## Approved B: Phase One namespace (2026-10-02)

Keep `mycodo/remote/{node_id}/...` for Phase One. Menuconfig root is exactly
`mycodo/remote`; the firmware appends `remote-node-01`. The heartbeat topic is
`mycodo/remote/remote-node-01/heartbeat`.
Preserve priority-aware `mycodo/local/...` and expanded topic proposals as future V2
design references. Do not apply them to current producers, consumers or ACLs.
A V2 migration needs an explicit approved grammar, implementation changes, acceptance
tests and rollback plan. This approval does not choose P0–P3 versus P0–P4, establish
a latency deadline, or implement priority handling.

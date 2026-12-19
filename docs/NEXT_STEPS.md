# Next Steps

## Current checkpoints (2026-12-18)

- [x] PR #8 LCD status and local heartbeat freshness merged into main (`210b63a`).
- [x] PR #9 bounded opt-in microSD CSV worker merged into main (`ca4a901`).
- [x] Isolated public OFF and ON builds passed with ESP-IDF 5.5.4 (1,935 and 1,936 steps).
- [x] Private ON image from the exact merged baseline built and verified; not flashed.
- [x] Standalone application boot metadata reconciled; protected rollback archive recovery verified.
- [x] Offline MQTT reconnect tests passed on Windows with MSVC C11 and assertions enabled. All 10 session cases, 12 heartbeat checks and 19 UI checks passed with zero failures and zero compiler warnings. See the [run details](CHANGELOG.md#2026-12-18--test-mqtt-session-freshness-offline).
- [x] Documented the complete [offline MSVC PowerShell recipe](BUILD_AND_FLASH_NOTES.md#run-the-offline-windows-host-tests), including fresh temporary output, optimized compiler flags, enabled assertions and failure checks. Documentation syntax review preserved the existing 41/41 evidence without rerunning tests.
- [x] Added the [Windows host-test workflow](../.github/workflows/host-tests.yml) for pull requests targeting `main`. Windows Application Control blocked the first executable during local workflow validation. The earlier 41/41 result is from a separate local run.
- [x] Verified the first [GitHub-hosted run](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50292712728) on `windows-2025` at PR #12 head `59cbb57b4d9f39f2706d3ab81b6dcdc22d160434`. MSVC `19.52.37032.0` passed 12/12 heartbeat checks, 19/19 UI checks and 10/10 MQTT session cases (41/41 total), with assertions enabled through `/UNDEBUG`, all three exits zero and zero compiler warnings. This hosted result is separate from the earlier local run and does not validate live hardware or Mycodo receipt.
- [x] [PR #12](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/12) merged at `21a27c8`. Its [final Windows run](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50294204315) passed all 41 offline checks with zero warnings.
- [x] Implemented the [advisory documentation check](../.github/workflows/docs-consistency.yml) locally. The [checker](../tools/check_docs.py) compares the full PR from the merge base to the event head. All 28 [offline fixtures](../tests/test_check_docs.py) passed.
- [x] Verified PR #13's first hosted runs at head `fa32f99e9eb5cf93fc1c451670f8b5ddc4d22025`. [Documentation CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50312379743) passed 28/28 fixtures before reporting “Out of scope”, with no evaluation errors. [Windows CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50312379283) passed 41/41 checks using MSVC `19.52.37032.0`, assertions enabled and zero compiler warnings.
- [x] [PR #13](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/13) merged at `d349a1c`, the baseline for the offline SD cases. Keep the documentation checker advisory and review false positives before considering enforcement.
- [x] Added 27 offline SD cases. All four Windows suites [compiled and linked](BUILD_AND_FLASH_NOTES.md#run-the-offline-windows-host-tests) with assertions enabled and zero warnings. In the separate local execution attempt, heartbeat passed 12/12, Windows Application Control blocked UI startup, and MQTT and SD never ran.
- [x] Verified the first hosted runs for draft [PR #14](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/14) at head `5eaf05cfa42086907dce58ec51c22a7858b7504c`. [Windows CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50417783066) passed 68/68 checks (12 heartbeat, 19 UI, 10 MQTT, 25 SD worker and 2 SD helper), with four zero exits, MSVC `19.52.37032.0`, assertions enabled and zero compiler warnings. [Documentation CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50417782962) passed 28/28 fixtures and reported “Out of scope” with no evaluation errors.
- [x] PR #14 merged at `872fa59`. At final head `c161f34`, [Windows CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50418666051) passed 68/68 with assertions enabled and zero warnings. [Documentation CI](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50418666066) passed 28/28 fixtures and reported “Out of scope”. These results supersede the pending PR #14 evidence in the build notes.
- [x] Implemented the optional [SD status for this boot](ARCHITECTURE.md#optional-microsd-status-for-this-boot). All four host suites compiled and linked locally without warnings. No test executables were launched. Keep Windows Application Control in place.
- [ ] Review the local change before authorizing publication. At the published head verify all 90 host cases (12 heartbeat, 40 UI, 10 MQTT, 28 SD), four zero exits, enabled assertions, zero warnings and 28 documentation fixtures. Review any documentation warnings.
- [ ] With separate approval, repeat the [public OFF and ON builds](BUILD_AND_FLASH_NOTES.md#build-the-optional-microsd-test) for ESP32-P4 with ESP-IDF 5.5.4 and separate fresh build and configuration paths. Check that OFF retains the original UI and dependencies and only ON includes the SD worker and label.
- [ ] Keep hardware maintenance on hold. Offline substitutes cannot establish current-boot card inactivity, card durability, physical display fit, live MQTT reconnect or Mycodo receipt. Never remove a powered card.
- [ ] Integrated microSD board validation: deferred. Resume only in an explicitly authorized maintenance session with a card-preservation plan, verified compatible image and rollback. Confirm four synchronized rows, successful cleanup, independent Mycodo timestamps and heartbeat continuity.
- [ ] Laptop CSV readback: deferred at owner's direction.
- [ ] End-to-end MQTT reconnect remains unverified. In a separately approved live session, keep Wi-Fi and board power on through an MQTT disconnect and reconnect. Confirm the old heartbeat age clears and only a successful new heartbeat restores Recent. Waiting can be brief because the board publishes immediately on connect. Independently confirm two increasing uptime readings saved by Mycodo about 30 seconds apart. The earlier power-cycle test covered a different failure.
- [ ] Consider documenting the fixed 90-second freshness threshold in configuration help and making the generic MQTT Failed label more informative without revealing network details.
- [ ] Later: real sensor drivers and safe actuator integration remain separate design/validation milestones.

The default build remains OFF for the microSD bench. No flashing, resetting, serial opening, card movement or live server changes are implied by documentation work.

## Historical October reconciliation backlog

These are the original audit checkpoints. Use the current checkpoints above first;
inspect live configuration before any broker changes. Do not assume that a historical unchecked item requires reinstallation.

The documentation below is based on MQTT implementation baseline
`aa18533cb7caf94af830689c0b00e5ee548f8f8a`. Refresh remote refs before the next task.
Do not recreate MQTT. A–K decisions are recovered in DECISIONS.md. A + B were
approved on 2026-10-02. Documentation review branch: `reconcile/mqtt-project-state-2026-10-02`.
The branch is based on the SHA above and targets `feature/mqtt-manager`. PR 2 passed
formal review and Ashley authorized its merge on 2026-10-02. This does not merge main;
use current GitHub refs for the final feature/reconciliation branch SHAs.

- [x] Record approval A + B and reconcile governing documentation together.
- [x] Review and authorize PR 2 for integration into the MQTT branch.
- [ ] Inspect the current Pi package/service/listener/security-file plan read-only.
- [ ] Back up inspected configuration and plan migration to `esp32_node01`, `mycodo_app`,
      `mqtt_test`, `/etc/mosquitto/mycodo.passwd` and `/etc/mosquitto/mycodo.acl`;
      preserve working access and never overwrite an existing password file.
- [ ] Correct the broker setup sequence and validate login, anonymous rejection and forbidden topics.
- [x] Use private settings on the December bench with the existing
      `mycodo/remote` root and 30-second heartbeat. Keep shared defaults public.
- [x] Verify three fresh periodic heartbeats on the current topic using the
      privately configured bench firmware. This does not validate a fresh build of main.
- [x] Verify Mycodo saves bench uptime and a read-only checker detects stale data
      and recovery during board power loss.
- [x] Verify the LCD goes Recent, Stale, then Recent during the separate heartbeat
      pause and confirm logging resumes after restoring normal firmware.
- [ ] Decide whether to deploy a persistent Mycodo freshness monitor.
- [ ] Test broker restart separately from Wi-Fi retry exhaustion and node power loss.
- [ ] Decide future V2 grammar, migration/rollback plan and priority tiers explicitly;
      Phase One stays on `mycodo/remote/{node_id}/...` under approval B.
- [ ] Confirm the printed physical board vendor/model before reconciling KLAYERS versus
      Waveshare naming; keep the functional HMI name and `remote-node-01` unchanged.
- [x] Implemented full-PR documentation checks locally. Hosted verification remains open in the current checkpoints.
- [ ] Design/validate HMI outbound requests and each actuator interface before real control.

## Implementation backlog

Checked items record past work. See [Project State](PROJECT_STATE.md) for
what was verified on the bench and what remains unknown about the board today.

## Commit Message Suggestions

After each major step, suggest a clear commit message. Good milestone messages for this project include:

- `Initial repo scaffold`
- `Add AGENTS.md project guidance`
- `Update project memory docs`
- `Add boot screen scaffold`
- `Add Wi-Fi manager`
- `Add MQTT manager`
- `Add mock telemetry`
- `Add LVGL home screen`

## Milestone: Repo Scaffold

Status: Completed.

- [x] Create beginner-friendly repository folder structure.
- [x] Add ESP-IDF `CMakeLists.txt` files.
- [x] Add `.gitignore`.
- [x] Add `sdkconfig.defaults`.
- [x] Add placeholder manager source files.
- [x] Add safe example config and MQTT example payloads.
- [x] Add project memory docs.
- [x] Add build and flash notes.
- [x] Add Git-friendly milestone and commit-message guidance.
- [x] Initialize Git once Git is installed or available on PATH in this environment. Git became available later on 2026-05-03 and the repository was initialized on `main`.
- [x] Configure repo-local Git identity for this repository only using `Ashley Paugh <codex@local>`.
- [x] Create the first commit: `Initial repo scaffold`.
- [x] Do a first ESP-IDF build check after ESP-IDF is installed. Verified on 2026-05-03 for target `esp32p4`.
- [x] Commit the generated `dependencies.lock` file so managed component versions stay reproducible across future builds.
- [x] Recover the local target configuration after `sdkconfig` was missing and complete a clean ESP-IDF 5.5.4 build on 2026-08-22. The regenerated config targets `esp32p4`, all `2003` build steps passed, and the firmware image remains `0x145990` bytes.

Suggested commit message: `Initial repo scaffold`

## Milestone: Boot Screen

Status: Source implemented, build-verified, flashed successfully, runtime-verified over serial, and visually verified on the physical Waveshare LCD by the user.

- [x] Confirm the correct Waveshare display and touch driver path.
- [x] Add LVGL as a managed dependency through the board-specific Waveshare BSP.
- [x] Show a simple boot/status screen.
- [x] Show firmware version, node ID, and connection placeholders.
- [x] Build the project from an ESP-IDF terminal. Verified on 2026-05-03 for target `esp32p4` after a one-line LVGL compatibility fix in `main/ui_manager.c`.
- [x] Build the image for this board's ESP32-P4 revision. On 2026-05-03, the project defaults were updated to support the detected `v1.3` chip by setting `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y` and `CONFIG_ESP32P4_REV_MIN_100=y`.
- [x] Flash the board. On 2026-05-03, `idf.py -p COM3 flash` completed successfully without using `--force`.
- [x] Verify the boot screen appears on the physical Waveshare display. The user visually confirmed the boot screen on hardware on 2026-05-03.
- [x] Re-check the hardware setup: LiPo disconnected, `USB TO UART` port used, data-capable USB-C cable, and no extra peripherals attached.
- [x] Confirm the port and basic download path work. `idf.py flash` reached the board on `COM3`.
- [x] Investigate the ESP-IDF or image configuration that is setting the minimum supported chip revision above this board's detected `v1.3`.
- [x] Capture startup output from the serial monitor. The first captured session on 2026-05-03 showed a stack dump and panic during display startup, and a later captured session on the same day showed a clean runtime boot after the PSRAM fix.
- [x] Investigate the runtime panic during display initialization before adding new features. The exact failure was `esp_lcd_new_panel_dpi(): no memory for frame buffer`, and the durable fix was to enable PSRAM in `sdkconfig.defaults`.
- [x] Re-run runtime verification after the display-memory fix. A clean `COM3` monitor session now shows 32 MB PSRAM detected at 200 MHz, `Display initialized`, `Touch 0x5d found`, backlight set, and `ui_manager: Boot screen initialized with Waveshare BSP and LVGL`.

Suggested commit message: `Add boot screen scaffold`

## Milestone: Wi-Fi

The private December bench build joined Wi-Fi. Shared builds use placeholders.

- [x] Add Wi-Fi station initialization.
- [x] Load safe placeholder settings first.
- [x] Decide how private local Wi-Fi credentials will be provided. Current choice: `idf.py menuconfig`, which stores them in the ignored `sdkconfig` file.
- [x] Show Wi-Fi connection state in logs and UI.
- [x] Keep the configured SSID and assigned IP address out of serial logs and UI state while preserving generic connection states, retry counts, and reason codes.
- [x] Add the hosted Wi-Fi component dependencies required by `esp32p4`.
- [x] Increase the single factory app partition size with a project-local `partitions.csv` so the display + Wi-Fi firmware fits.
- [x] Align the image header with the board's physical 32 MB flash and re-verify boot on `COM3`.
- [x] Rebuild, flash on `COM3`, and monitor the Wi-Fi startup and retry logs.
- [x] Confirm Wi-Fi connectivity on the private bench build.

Suggested commit message: `Add Wi-Fi manager`

## Milestone: MQTT

The December bench build connected to the Pi broker using private settings.

- [x] Add ESP-IDF MQTT client setup.
- [x] Add safe menuconfig-backed MQTT broker settings.
- [x] Start MQTT only after Wi-Fi is connected.
- [x] Subscribe to command topics.
- [x] Publish connection status and heartbeat messages.
- [x] Publish stub telemetry with null sensor values.
- [x] Add reconnect behavior through the ESP-MQTT client.
- [x] Log inbound command/config/control topics and publish stub acknowledgements instead of executing controls.
- [x] Show MQTT status on the existing boot/status screen.
- [x] Keep the broker hostname or IP and broker port out of serial logs, UI state, and published MQTT payloads.
- [x] Rebuild the privacy-hardened firmware with the existing ESP-IDF 5.5.4 `esp32p4` configuration. All 4 incremental Ninja steps passed on 2026-09-20.
- [x] Merge refreshed `origin/main` at `6038a21` into `feature/mqtt-manager` while preserving the MQTT and network-privacy work. The merged firmware completed all 1,992 ESP-IDF 5.5.4 build steps successfully on 2026-09-20 and was not flashed.
- [x] Build, flash on `COM3`, and confirm that placeholder settings fail safely without breaking the display or Wi-Fi milestones.
- [x] Confirm the private bench build connects to Mosquitto on the Raspberry Pi 4B.

Suggested commit message: `Add MQTT manager`

## Milestone: Mock Telemetry

Status: Not started.

- [ ] Publish fake temperature and humidity telemetry.
- [ ] Include firmware version and node ID.
- [ ] Confirm messages with `mosquitto_sub`.
- [ ] Add Mycodo-side notes for reading the mock telemetry.

Suggested commit message: `Add mock telemetry`

## Milestone: UI Pages

PR #8 implements the read-only status screen. Additional pages remain planned.

- [x] Add Wi-Fi, MQTT, uptime and board-side heartbeat status.
- [ ] Add telemetry page.
- [ ] Add output status page.
- [ ] Add safety page.
- [ ] Add settings/about page.

Suggested commit message: `Add LVGL home screen`

## Milestone: Mycodo Integration

Mycodo saved bench uptime on December 4 and 5. Broader integration remains open.

- [x] Document discovery-first MQTT setup and approved account/topic targets.
- [ ] Verify Mycodo MQTT input setup against the installed version.
- [ ] Document Mycodo command publishing setup.
- [ ] Confirm topic names and JSON payloads.
- [ ] Add acknowledgement handling.

Suggested commit message: `Add Mycodo MQTT integration notes`

## Milestone: Real Sensors

Status: Not started.

- [ ] Choose first sensor.
- [ ] Document wiring.
- [ ] Add driver code.
- [ ] Validate readings before publishing them as real telemetry.

Suggested commit message: `Add first real sensor`

## Milestone: Real Outputs

Status: Not started.

- [ ] Choose first output device.
- [ ] Review safety requirements.
- [ ] Document relay/driver wiring.
- [ ] Add fail-safe output initialization.
- [ ] Add command timeout behavior.
- [ ] Test with output hardware disconnected first.

Suggested commit message: `Add first safe output control`

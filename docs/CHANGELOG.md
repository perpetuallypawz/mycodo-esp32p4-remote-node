# Changelog

## 2026-12-18 — Show SD bench progress and cleanup for this boot

- Added a synchronized RAM snapshot and an opt-in LCD label. Only four distinct synced rows followed by successful close, unmount and SPI release produce Complete. Failure messages tell the operator to keep the card inserted. The default display, MQTT behavior and CSV writes are unchanged.
- Extended the existing tests with 21 UI cases and one immediate-completion and fresh-boot scenario. Added assertions during startup, row sync, cleanup and after worker exit.
- Local compile and link only with MSVC `19.51.36260.0`, C11 and `/O2 /MD /W4 /UNDEBUG`. All four suites built with assertions enabled and zero warnings. None of the 90 cases ran. Hosted execution, firmware builds and board validation remain pending.

## 2026-12-18 — Verify hosted SD lifecycle regression tests

- Verified the initial automatic CI runs for [PR #14](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/pull/14) at head `5eaf05cfa42086907dce58ec51c22a7858b7504c` targeting main at `d349a1c7a8addd20dc1d1382926f271128909afe`.
- [Windows run 50417783066](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50417783066) passed 12 heartbeat, 19 UI, 10 MQTT session and 27 SD cases (68/68 total). All four suites exited zero. MSVC `19.52.37032.0` built with C11 `/O2 /MD /W4 /UNDEBUG`, assertions enabled and zero compiler warnings. [Documentation run 50417782962](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50417782962) passed 28/28 fixtures and reported “Out of scope” for the test, workflow and documentation changes without evaluation errors.
- Read-only review confirmed the harness exercises the production worker with isolated substitutes, resets state between cases, checks exact CSV records and cleanup order, and injects queue and storage failures. Its simulated timeout and queue behavior leave actual ESP32 scheduling and physical storage behavior for separate validation.
- These hosted results are separate from the earlier local compile/link checks and the local execution attempt blocked by Windows Application Control. Current-boot card inactivity, integrated SD board validation, laptop CSV readback, live MQTT reconnect and Mycodo receipt remain unverified. Hardware maintenance stays on hold. The documentation follow-up awaits its own automatic CI runs and final review.

## 2026-12-18 — Add offline SD lifecycle regression tests

- Added a fourth Windows suite with 25 scenarios for the production SD worker and two direct file helper cases. In-memory substitutes check the CSV bytes, short writes, timeouts, duplicate timestamps, full queue, failures and cleanup order. Late heartbeats must cause no more storage activity.
- Local execution stopped after 12/12 heartbeat checks passed. Windows Application Control blocked the UI executable before startup. MQTT and SD were not executed. The earlier 41/41 result covers the original three suites only.
- In a separate compile-only check, MSVC 19.51.36260.0 x64 compiled and linked all four suites with `/std:c11 /O2 /MD /W4 /UNDEBUG`, zero warnings and zero errors. No test binaries ran during that check. Hosted execution is pending.
- Production firmware and the default-OFF SD bench are unchanged. Integrated board testing, laptop CSV readback and live MQTT reconnect with independent Mycodo receipt remain deferred.

## 2026-12-18 — Verify hosted advisory documentation checks

- At PR #13 head `fa32f99e9eb5cf93fc1c451670f8b5ddc4d22025`, [documentation run 50312379743](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50312379743) passed 28/28 fixtures and classified the CI and documentation changes as “Out of scope”. The comparison completed without evaluation errors.
- [Windows run 50312379283](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50312379283) passed 12 heartbeat, 19 UI and 10 MQTT session checks (41/41 total), all three exits zero. MSVC `19.52.37032.0` used `/UNDEBUG` to enable assertions and emitted zero compiler warnings. Both automatic runs succeeded on attempt 1.
- Documentation findings remain advisory. This hosted evidence is separate from the earlier local fixtures and does not establish live MQTT reconnect, Mycodo receipt or integrated microSD behavior. Laptop CSV readback remains deferred.

## 2026-12-18 — Add advisory documentation checks for firmware and configuration

- Added a separate [GitHub Actions workflow](../.github/workflows/docs-consistency.yml) for PRs targeting `main`. It runs offline fixtures before comparing the merge base with the exact PR head. Documentation, test and CI changes alone are out of scope.
- D01 and D02 warn when Next Steps or Changelog lacks a content update. D03 checks for a new `## YYYY-MM-DD` heading with a summary. Multiple entries can share a date. Whitespace-only changes do not count.
- D04, D05 and D06 suggest reviewing build notes, MQTT topics and architecture or decisions when relevant files change. Warnings and notices are informational. Fixture failures and comparison errors fail the optional job. Reviewers still need to check accuracy.
- On PAWZ_LTP, 28/28 Python fixtures passed, including PR #9's two-commit history. Local YAML, workflow configuration and Bash syntax checks passed. Hosted execution was pending when the checker was added. The existing 41 Windows host checks are unchanged. Live MQTT reconnect, Mycodo receipt after reconnect, integrated microSD testing and laptop CSV readback remain deferred.

## 2026-12-18 — Verify hosted Windows host tests

- Verified the first automatic [GitHub Actions run 50292712728](https://github.com/perpetuallypawz/mycodo-esp32p4-remote-node/actions/runs/50292712728), attempt 1, for PR #12 head `59cbb57b4d9f39f2706d3ab81b6dcdc22d160434`. The temporary PR merge checkout had the same file tree as that head.
- On `windows-2025`, MSVC `19.52.37032.0` passed 12/12 heartbeat checks, 19/19 UI checks and 10/10 MQTT session cases (41/41 total). All three executables exited zero, assertions were enabled through `/UNDEBUG`, and the logs contained zero compiler warnings.
- This hosted evidence is separate from the earlier 41/41 local result and the blocked local workflow attempt. Real ESP32 scheduling, live MQTT reconnect and independent Mycodo receipt remain unverified. Integrated microSD board validation and laptop CSV readback remain deferred.

## 2026-12-18 — Add offline Windows host-test CI

- Added a [read-only GitHub Actions job](../.github/workflows/host-tests.yml) for pull requests targeting `main`. It uses the documented MSVC C11 flags with assertions enabled and writes temporary files outside the checkout.
- Validated YAML and PowerShell syntax locally. On PAWZ_LTP, MSVC 19.51.36260.0 compiled the heartbeat suite, then Windows Application Control blocked its launch. The job stopped before any tests ran. Security settings were unchanged.
- The earlier local run passed 41/41 with zero warnings. GitHub-hosted execution was unverified when the workflow was added. Offline tests cannot confirm ESP32 scheduling, live MQTT reconnect or readings saved by Mycodo.

## 2026-12-18 — Document the offline MSVC test recipe

- Added the complete three-suite PowerShell recipe to [Build and Flash Notes](BUILD_AND_FLASH_NOTES.md#run-the-offline-windows-host-tests), using the recorded successful MSVC commands and portable temporary paths.
- Documented the x64 Developer PowerShell prerequisite, fresh output directory, optimized build, enabled assertions and failure checks. Windows security controls must remain enabled.
- Checked PowerShell syntax and the documentation diff without running the recipe. Retained the existing 41/41 passing results and zero compiler warnings. Real ESP32 scheduling, live reconnect and independent Mycodo receipt remain unverified.

## 2026-12-18 — Test MQTT session freshness offline

- Added [10 offline session cases](../tests/mqtt_session_test.c) using the actual MQTT manager and application state from `1c8168f`. Host substitutes provide fake time, publish results and events. Firmware and existing tests are unchanged.
- Checked manager and synchronized application state after disconnect, error, reconnect, failed publishes and late returns from the old session. Verified that a QoS 0 return of zero can restore Recent in the current session and that `MQTT_EVENT_PUBLISHED` leaves Waiting and Stale unchanged.
- Verified Recent at 89,999,999 microseconds since the last successful heartbeat, Stale at 90,000,000 and 90,000,001, and recovery on a new success.
- On PAWZ_LTP, MSVC 19.51.36260.0 x64 passed 12/12 heartbeat checks, 19/19 UI checks and 10/10 session cases with zero failures and zero compiler warnings. Each suite compiled separately in a fresh temporary output directory using `/TC /std:c11 /utf-8 /W4 /UNDEBUG /O2 /MD /Imain`. Only the session suite used `/Itests\host_stubs`. Windows Application Control blocked earlier default and Debug session executables before any cases ran.
- This run checks local publish results with simulated events. Live MQTT reconnect, board timing and independent confirmation of saved Mycodo readings remain open.

## 2026-12-18 — Refresh README and merged project status

- Reframed the README around implemented capabilities, Pi/Mycodo architecture, verified bench evidence and current limitations.
- Recorded PR #8 and #9 merges, the isolated OFF/ON build results and the private opt-in build validation without publishing private artifacts or configuration.
- Distinguished earlier standalone storage success from deferred integrated hardware validation; kept reconnect and CSV readback separate.
- Corrected outdated MQTT branch guidance and reconciled current next steps. Documentation only; no firmware, settings or hardware changes.

## 2026-12-17 — Document the optional microSD bench test

- Recorded the isolated ESP-IDF 5.5.4 PowerShell builds for `ebcb7ed`. Both
  default OFF and opt-in ON passed with public placeholders. The integrated
  code has not been tested on the board.
- Separated the owner's December 5 standalone results from the build checks.
  Laptop CSV readback remains deferred.

## 2026-12-15 — Reconcile PR #8 with the December bench record

- Prepared an isolated local candidate using `main` at `db98f7bf` and PR #8
  at `8e9dbbe6`. Kept PR #7's README and the December 4 test record.
- Recorded the separate December 5 private build, app-only flash, LCD
  confirmation and Mycodo saves at 4:26:49 AM and 4:27:19 AM Arizona time.
  A later microSD app ran on the board. The currently installed image is unknown.
- Repeated the clean ESP-IDF 5.5.4 build using only public defaults. All
  1,935 build steps, 12 heartbeat checks, 19 status checks and eight static
  LVGL text-fit checks passed locally. No flash or live Mycodo test was run.

## 2026-12-05 — Add the read-only LCD on the PR #8 branch

- Added Wi-Fi, MQTT, uptime and heartbeat status. The screen reports
  **Stale** after 90 seconds without a successful local heartbeat publish.
  A new MQTT session clears the old time. Mycodo confirms saved readings.
- Included the tested ESP32-C6 transport settings, LCD fonts and host tests.
  Kept MQTT topics, timing, QoS, partitions and outputs unchanged. The
  public build used placeholders and excluded the temporary heartbeat pause.
- The shareable ESP-IDF 5.5.4 build passed 1,935 steps, 31 host checks and
  eight static LCD text-fit checks. Only the private build was flashed.

## 2026-12-05: Document the December 4 heartbeat bench tests

- Recorded Wi-Fi, MQTT and Mycodo database logging verified on the privately
  configured bench setup, not on a clean build of main.
- Recorded two distinct recovery checks: a board power outage observed through
  Mycodo's saved timestamps, and a connected heartbeat pause observed on the LCD.
- Recorded restoration of the normal firmware and two fresh saved heartbeats.
  No persistent alert, environmental sensing or real output control is claimed.
- Documentation only; this change does not flash firmware or alter Mycodo.

## 2026-10-02: Reconcile project memory and approved A + B

- Prepared a commit-pinned source audit and full A–K decision records.
- Added project state and a conflict register with proposed and verified status separated.
- Replaced stale main-based MQTT implementation guidance with discovery-first commissioning.
- Preserved existing MQTT firmware, topic root and privacy behavior.
- No firmware build, hardware test, Pi configuration change or main merge was performed.
- Recorded approval A: `esp32_node01`, `mycodo_app`, `mqtt_test`,
  `/etc/mosquitto/mycodo.passwd` and `/etc/mosquitto/mycodo.acl` as security targets,
  with live deployment explicitly unverified.
- Recorded approval B: existing Phase One tree retained; priority-aware expanded topics
  preserved for a future explicit V2 migration.
- Strengthened AGENTS startup, documentation, conflict-resolution and handoff requirements.
- Added PROJECT_STATE, the audit, topics and broker setup directly to the AGENTS startup list.
- Recorded KLAYERS/Waveshare physical-board naming as unresolved pending hardware confirmation.
- Redacted the historical LAN address from the conflict register and made the read-only
  Pi command fallback fully copyable.
- Formally reviewed PR 2 and recorded Ashley's authorization to integrate it into
  `feature/mqtt-manager`; PR 1 remains the separate future path to main.
- Dedicated documentation review targets the existing MQTT branch; publication details
  are recorded in GitHub and the task handoff.


## 2026-09-20

- Merged refreshed `origin/main` at `6038a21` into `feature/mqtt-manager`, keeping the MQTT manager and network-privacy changes while adopting the newer README board and project wording.
- Built the merged firmware successfully with ESP-IDF 5.5.4; all 1,992 Ninja steps passed, the image remains `0x1458e0` bytes, and the board was not flashed.
- Removed the configured Wi-Fi SSID, assigned IP address, MQTT broker endpoint, and broker port from serial logs, UI state, and published MQTT status.
- Kept useful generic connection states, Wi-Fi retry counts and reason codes, MQTT transport error codes, topics, and message IDs without printing masked network identifiers.
- Documented that the current plain-TCP MQTT milestone is limited to a trusted local network, with no router port forwarding or direct internet exposure; TLS remains later work.
- Rebuilt successfully with the existing ESP-IDF 5.5.4 `esp32p4` configuration: all 4 incremental Ninja steps passed and the firmware image is `0x1458e0` bytes (`1333472` bytes). The board was not flashed.

## 2026-08-22

- Diagnosed the ESP-IDF extension report and confirmed that Reconfigure was falling back to target `esp32` because the generated `sdkconfig` file was missing.
- Removed only the incomplete, ignored `build/` directory, ran `idf.py set-target esp32p4`, and verified that the regenerated local `sdkconfig` contains `CONFIG_IDF_TARGET="esp32p4"`.
- Completed a clean ESP-IDF 5.5.4 build with the current EIM-managed installation under `C:\Espressif\v5.5.4`.
- Verified all `2003` build steps, the ESP32-P4 bootloader, the custom 32 MB flash layout, and the final firmware image.
- Confirmed the firmware image remains `0x145990` bytes, leaving `0x1eaa670` bytes (96%) free in the `0x1ff0000` factory partition.
- Recorded the current EIM tool paths and the process-local UTF-8 workaround needed when a legacy Windows console raises a Python `UnicodeEncodeError`.
- Did not flash the board during this maintenance build.

## 2026-05-03

- Created the initial ESP-IDF repository scaffold for `mycodo-esp32p4-remote-node`.
- Added modular placeholder source files for app state, MQTT, UI, sensors, controls, storage, safety, and logging.
- Added safe example config, MQTT topic notes, and sample MQTT JSON messages.
- Added beginner documentation for setup, architecture, Mycodo MQTT planning, first flash checks, and hardware safety.
- Added persistent project memory docs: `AGENTS.md`, `PROJECT_CONTEXT.md`, `ARCHITECTURE.md`, `DECISIONS.md`, `NEXT_STEPS.md`, and `CHANGELOG.md`.
- Added `docs/BUILD_AND_FLASH_NOTES.md` and updated project-memory instructions so meaningful future changes must update relevant docs instead of relying on chat history.
- Added Git-friendly milestone guidance and suggested commit messages for future major steps.
- Checked `git --version` again from this environment; Git is still not available on PATH, so repository initialization, staging, and the first commit could not be completed here.
- Git later became available on PATH, and the repository was initialized on the `main` branch.
- Configured repo-local Git identity for this repository only as `Ashley Paugh <codex@local>`.
- Prepared the repository for its first commit, `Initial repo scaffold`.
- Created the first Git commit: `Initial repo scaffold`.
- Added the first real UI milestone: a Waveshare BSP + LVGL boot/status screen for the ESP32-P4-WIFI6-Touch-LCD-7B board.
- Added `main/idf_component.yml` so the firmware component pulls in the exact board-specific Waveshare BSP dependency.
- Updated the README and project-memory docs to verify the scaffold, explain file purposes, and record the new boot-screen milestone.
- Attempted the first ESP-IDF build verification with `idf.py set-target esp32p4`, but the check stopped immediately because `idf.py` is not installed or not available on PATH in this shell.
- Verified the first real ESP-IDF build for target `esp32p4` after activating the installed ESP-IDF 5.5.4 toolchain from `C:\Espressif`.
- Fixed a one-line LVGL compatibility issue by replacing `LV_OPA_95` with `LV_OPA_90` in `main/ui_manager.c`.
- Added the generated `dependencies.lock` file to pin managed component versions for reproducible ESP-IDF builds.
- Attempted the first hardware flash test with the LiPo disconnected and the board powered through the `USB TO UART` port only.
- Confirmed `idf.py flash` could auto-detect `COM3`, connect to the ESP32-P4, and identify the chip as revision `v1.3`.
- The first real flash blocker is not the cable or COM port path; flashing stopped because the built bootloader requires chip revision range `v3.1 - v3.99`.
- Updated the first-flash checklist and build notes with the safer USB-to-UART-only setup and the observed chip-revision blocker.
- Confirmed the installed toolchain version is `ESP-IDF v5.5.4`.
- Updated `sdkconfig.defaults` so the project explicitly supports earlier ESP32-P4 silicon, including this board's detected revision `v1.3`, by enabling `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y` and `CONFIG_ESP32P4_REV_MIN_100=y`.
- Re-ran `idf.py fullclean`, `idf.py set-target esp32p4`, `idf.py reconfigure`, and `idf.py build`, and the build passed with the revision-compatible settings.
- Successfully flashed the revision-compatible image to the board on `COM3` without using `--force`.
- Confirmed the next remaining hardware check is visual/runtime verification: the display still needs human confirmation, and one later `monitor` attempt found stale monitor processes holding `COM3`.
- Retried clean serial monitor verification on `COM3` and confirmed the port problem was partly caused by stale `idf.py monitor` helper processes.
- Captured startup output from a background monitor session and confirmed the current boot path is not healthy: the firmware reaches a stack dump and panic during display initialization.
- The first real runtime backtrace now points at `bsp_display_lcd_init` in the managed Waveshare BSP component, followed by `_esp_error_check_failed` and `panic_abort`.
- Investigated the exact display-init failure and confirmed the real root cause was `esp_lcd_new_panel_dpi(): no memory for frame buffer`, not a wrong Waveshare BSP call sequence.
- Updated `sdkconfig.defaults` so the project enables the PSRAM settings the 7-inch MIPI display stack requires: `CONFIG_IDF_EXPERIMENTAL_FEATURES=y`, `CONFIG_SPIRAM=y`, `CONFIG_SPIRAM_MODE_HEX=y`, and `CONFIG_SPIRAM_SPEED_200M=y`.
- Re-ran `idf.py fullclean`, `idf.py set-target esp32p4`, `idf.py reconfigure`, and `idf.py build` with the working `ESP-IDF v5.5.4` environment, and the build passed.
- Reflashed the board on `COM3` and captured a clean runtime boot log showing PSRAM initialization, `Display initialized`, touch detection, backlight setup, and `ui_manager: Boot screen initialized with Waveshare BSP and LVGL`.
- Cleaned up the stale `idf.py` and `idf_monitor.py` helper processes after the timed monitor wrapper so `COM3` is free for the next hardware check.
- Recorded the user's visual hardware confirmation that the boot screen appears correctly on the physical Waveshare LCD.
- Added a first hosted Wi-Fi station manager milestone for `esp32p4`, including serial logs for Wi-Fi startup, retries, disconnects, and safe failure after the retry limit.
- Added `main/Kconfig.projbuild` so real local Wi-Fi credentials can be set through `idf.py menuconfig` and stored in the ignored `sdkconfig` file instead of Git-tracked source files.
- Added a project-local `partitions.csv` and updated `sdkconfig.defaults` to use it, increasing the single factory app partition from 1 MB to 1984 KB so the display + Wi-Fi firmware fits without OTA yet.
- Re-ran `idf.py fullclean`, `idf.py set-target esp32p4`, `idf.py reconfigure`, and `idf.py build`, and the Wi-Fi-enabled build passed.
- Reflashed the partition-fixed Wi-Fi build on `COM3` and captured runtime logs showing the display boot path still initializes successfully.
- Captured hosted Wi-Fi startup logs showing placeholder credentials, connection attempts, disconnect reason `201`, five retries, and a final safe failure state instead of endless retries.
- Updated `sdkconfig.defaults` so the image header now explicitly matches the Waveshare board's 32 MB flash by setting `CONFIG_ESPTOOLPY_FLASHSIZE_32MB=y` and `CONFIG_ESPTOOLPY_FLASHSIZE="32MB"`.
- Expanded `partitions.csv` again so the simple single factory app layout now uses a `0x1ff0000` factory partition while still keeping `nvs` and `phy_init`.
- Rebuilt, reflashed, and re-monitored the flash-size-cleanup image on `COM3`; the bootloader now reports `SPI Flash Size : 32MB`, the display still initializes successfully, and Wi-Fi still fails safely with placeholder credentials after five retries.
- Replaced the old MQTT placeholder module with a real `mqtt_manager` that uses ESP-IDF's bundled MQTT client, menuconfig-backed broker settings, and the topic root `mycodo/remote/{node_id}`.
- Added safe placeholder MQTT defaults, stub status/heartbeat/telemetry publishes, subscriptions for `cmd/#`, `config/#`, and `control/#`, and stub-only acknowledgement events for inbound messages.
- Updated the boot/status screen and shared app state so MQTT status is surfaced alongside Wi-Fi state.
- Built, reflashed, and monitored the MQTT milestone on `COM3`; the display still initialized correctly, Wi-Fi still failed safely with placeholder credentials, and MQTT correctly stayed gated behind Wi-Fi instead of starting unsafely.

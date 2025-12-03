## ESP32 Smart Home Hub — Project Overview

### 1. Product Principles
- Security, robustness, and reliability are non‑negotiable because the hub targets commercial deployments.
- The system must be easy to use, service, and repair.
- Debug/bench firmware builds may be verbose, but release builds expose only critical telemetry.

### 2. Open-Source Expectations
- Source must be easy to read, well organised, and free of personal data.
- Licensing needs to be explicit; all third-party assets require proper attribution.
- No unnecessary bloat—keep dependencies minimal and documented.

### 3. Reference Hardware & Datasheets
- Target board: **ESP32-C6-DevKitC-1-N8** (Botland product page, user guide, datasheet, TRM, errata, and ESP-IDF docs are linked below for quick access).
  - https://botland.com.pl/moduly-wifi-i-bt-esp32/24608-esp32-c6-devkitc-1-n8-wifibluetoothzigbeethread-plytka-rozwojowa-z-ukladem-esp32-c6-wroom-1-5904422385644.html
  - https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c6/esp32-c6-devkitc-1/user_guide.html
  - https://documentation.espressif.com/esp32-c6-wroom-1_wroom-1u_datasheet_en.pdf
  - https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf
  - https://docs.espressif.com/projects/esp-chip-errata/en/latest/esp32c6/index.html
  - https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/get-started/index.html
  - https://docs.espressif.com/projects/esp-idf/en/latest/esp32c6/api-reference/index.html

### 4. Feature Targets
- **Connectivity:** Zigbee, Bluetooth LE, and WiFi (plus Matter over Thread in the roadmap). When WiFi and Zigbee must coexist, we offload Zigbee to an ESP32-H2 linked over GPIO/UART.
- **Radio constraint:** Because the ESP32-C6 cannot run WiFi and Zigbee simultaneously at full performance, the firmware offers a build-time switch (`CONFIG_APP_ENABLE_ZIGBEE`) and a dual-controller bridge plan.
- **Dual-controller bridge concept:** ESP32-C6 (hub) ↔ ESP32-H2 (Zigbee) over framed UART (GPIO4/5 ↔ GPIO6/7 with optional RTS/CTS). The H2 streams attribute updates and accepts commands; the C6 handles WiFi/BLE/cloud.
  - **Status (Dec 2025):** UART1 with DMA framing, CRC, startup handshake, and stats tracking is implemented on both ends. CLI commands (`zb_info`, `zb_debug`, `zb_check`) expose runtime health.
- **Stateful services:** Automation rules, timing, user profiles, device registry, cloud-backed configuration, and secure storage (encrypted NVS + SPIFFS/LittleFS for history/logs).
- **Networking security:** Every transport (BLE provisioning, WiFi, Zigbee, cloud MQTT) must default to encrypted/authenticated channels. Clear-text is allowed only when the third-party protocol cannot encrypt.
- **Status LED semantics:**
  - Pairing → blue blink.
  - Idle → green blink.
  - Applying state change → red pulse (2–8%).
  - Updating firmware → solid purple.
  - Cloud sync → purple blink.
  - **UART bridge indicator:** Yellow pulse for each framed UART TX/RX so both devkits blink in sync when the serial cable is healthy.
- **Debugging tools:**
  - Built-in UART CLI with auto log-pause (commands: `restart`, `free`, `zb_info`, `zb_debug`, `zb_check`, `ble_scan`, `log_level`, etc.).
  - Configurable log verbosity via Kconfig + runtime toggles.
- **OTA expectations:** Dual-app partitions, MD5 verification, rollback-on-fail, and telemetry back to the cloud when an OTA image is marked bad.
- **Ecosystem alignment:** Remain compatible with major smart-home brands (Xiaomi, Samsung, Tuya, Z-Wave) through open APIs and Matter bridging.

### 5. Dual-ESP32 Communication Reference
To unlock simultaneous Zigbee and WiFi/BLE deployments we will keep the split-brain model described below.

#### Candidate Physical Links
- **Framed UART (2 wires + GND):** 2–4 Mbps with TLV framing (`msg_type`, `length`, `payload`, `CRC16`).
- **SPI Master/Slave:** ~20 Mbps for future bulk transfers (OTA fragments, streaming logs).
- **Parallel mailbox:** 8-bit bus + strobes for sub-microsecond latencies if required.
- **I2C/1-Wire fallback:** Low duty-cycle telemetry or configuration sync.

#### Protocol Building Blocks
1. Transport-neutral opcode map.
2. CRC/sequence/replay protection so either MCU can reboot independently.
3. Lightweight AES-CCM security envelope (shared manufacturing key) once we exit lab prototypes.
4. Dedicated GPIO interrupts (`INT_ZB`, `INT_WIFI`) for wake-ups.
5. Boot negotiation pins so the "owner" MCU can drop the peer into bootloader/OTA mode.

#### Reference Wiring (C6 ↔ H2)
| Link                | C6 Pin      | H2 Pin      | Direction | Purpose               |
| ------------------- | ----------- | ----------- | --------- | --------------------- |
| UART TX             | GPIO4/U1TXD | GPIO6/U1RXD | C6 → H2   | Commands/handshakes   |
| UART RX             | GPIO5/U1RXD | GPIO7/U1TXD | H2 → C6   | Telemetry/events      |
| RTS/CTS             | GPIO12/13   | GPIO10/11   | Bi-dir    | Hardware flow control |
| INT_ZB_READY        | GPIO6       | GPIO8       | C6 → H2   | Wake Zigbee MCU       |
| INT_WIFI_READY      | GPIO7       | GPIO9       | H2 → C6   | Notify new events     |
| RESET_H2            | GPIO8       | EN          | C6 → H2   | Remote reset          |
| BOOT_H2             | GPIO9       | GPIO0       | C6 → H2   | Force bootloader      |
| Optional fault line | GPIO14      | GPIO12      | Bi-dir    | Share watchdog state  |
| Ground              | GND         | GND         | —         | Common reference      |

**Bench power tips:** Keep each devkit on its own USB supply, tie grounds together, shorten the UART cable, and avoid regulator back-feed. When we coalesce onto one PCB, feed both MCUs from the same 3.3 V rail with proper decoupling/ferrites.

### 6. Current Status (3 Dec 2025)
- UART handshake + stats implemented on both MCUs; CLI command `zb_check` performs a live handshake.
- LED instrumentation mirrors UART activity on both boards for visual debugging.
- Auto-detect flashing workflow via `scripts/auto_flash.py` (esptool chip-id scan + delegate to `run_c6.sh` / `run_h2.sh`).
- `setup_env.sh` standardises ESP-IDF v6.1 activation and ccache (50 GB cap).
- Documentation refreshed and a daily engineering log (`docs/STATUS_2025-12-03.md`) captures what was built/tested.

### 7. Developer Workflow (Build/Flash)
1. `source setup_env.sh` from repo root to activate ESP-IDF and ccache.
2. Use `scripts/run_c6.sh` / `scripts/run_h2.sh` for single-target build/flash/monitor cycles.
3. Use `scripts/run_both.sh` (optionally `--parallel` for tmux) to orchestrate both firmwares.
4. Use `scripts/auto_flash.py --action build-flash` to auto-detect which `/dev/ttyUSB*` belongs to which board.

### 8. Roadmap & Next Actions
- **Short term:**
  - Exercise the handshake/LED pipeline on hardware and capture CLI logs in docs.
  - Add automated tests for UART framing + handshake structs.
  - Define the JSON/CBOR payload map that will ride over the UART link (device joins, attribute updates, commands).
  - Finish BLE provisioning workflow and tie it into cloud onboarding.
- **Mid term:**
  - Flesh out the automation engine + rule storage.
  - Stand up the custom cloud MQTT broker with auth + OTA reporting.
  - Integrate Matter bridge mode (ESP-Matter) once the Zigbee link is production-stable.

### 9. Strategic Decisions
- Matter is the long-term north star (both Bridge and Controller roles).
- Zigbee role: Coordinator by default with Router fallback.
- Cloud: Custom backend with MQTT/TLS plus compatibility layers for third-party ecosystems.
- Provisioning: BLE-first approach using Protocomm.
- Error handling: strict `esp_err_t` checking and a global error state machine.
- Storage: encrypted NVS for config, SPIFFS/LittleFS for logs (500 lines) + short-term history.
- Licensing: GPL (tentative) — revisit before public release.

### 10. Documentation Index
- [System Architecture](docs/SYSTEM_ARCHITECTURE.md)
- [Security Strategy](docs/SECURITY_STRATEGY.md)
- [OTA Update Strategy](docs/OTA_UPDATE_STRATEGY.md)
- [Error Handling Strategy](docs/ERROR_HANDLING_STRATEGY.md)
- [Matter Integration](docs/MATTER_INTEGRATION.md)
- [Daily Engineering Log – 3 Dec 2025](docs/STATUS_2025-12-03.md)



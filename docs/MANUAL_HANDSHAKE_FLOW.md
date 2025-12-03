# Manual Handshake Execution Flow

This document describes the step-by-step procedure that occurs within the firmware when the user executes the `zb_handshake` command in the CLI.

## 1. User Input (CLI Layer)
**Location:** `main_controller/src/cli/cli_manager.cpp`

When you type `zb_handshake` and press ENTER:
1. The ESP-IDF Console component matches the string "zb_handshake" to the registered command `zb_handshake_cmd`.
2. It executes the callback function `zb_handshake_console`.

```cpp
static int zb_handshake_console(int argc, char** argv) {
  g_logging_paused = false; // Ensures logs are visible immediately
  zigbee_link_send_manual_handshake(); // Calls the connectivity layer
  return 0;
}
```

---

## 2. Connectivity Layer Entry
**Location:** `main_controller/src/connectivity/zigbee_link.cpp`

The function `zigbee_link_send_manual_handshake` is the bridge between the CLI and the core logic.

1. **Logging**: It prints "Manual handshake requested".
2. **Debug Info**: It prints the currently configured GPIO pins for UART. This is crucial for verifying your wiring.
3. **Action**: It calls the internal helper `send_handshake_frame()`.

```cpp
esp_err_t zigbee_link_send_manual_handshake(void) {
  ESP_LOGI(kTag, "Manual handshake requested");
  // Prints: "UART Config: TX Pin: 4, RX Pin: 5" (Example pins)
  ESP_LOGI(kTag, "UART Config: TX Pin: %d, RX Pin: %d", ...);
  return send_handshake_frame();
}
```

---

## 3. Payload Construction
**Location:** `main_controller/src/connectivity/zigbee_link.cpp`

Inside `send_handshake_frame()`, the code prepares the data packet (struct) that needs to be sent to the other chip (ESP32-H2).

1. **Build Struct**: It calls `build_local_handshake()` to populate a C struct `zb_link_handshake_t`.
   - **Version**: `0x01`
   - **Role**: `0x01` (Hub/Main Controller)
   - **Secret**: A random byte generated at startup (used to ensure we aren't talking to ourselves).
   - **Baud Rate**: `921600` (or whatever is configured).
2. **Log Details**: It prints the contents of this struct to the console so you can see exactly what data is being sent.

```cpp
typedef struct {
  uint8_t version;   // 1 byte
  uint8_t role;      // 1 byte
  uint8_t flags;     // 1 byte
  uint8_t secret;    // 1 byte
  uint32_t baud_rate;// 4 bytes
} zb_link_handshake_t; // Total payload size: 8 bytes
```

---

## 4. Frame Encoding & Transmission
**Location:** `main_controller/src/connectivity/zigbee_link.cpp` -> `send_frame()`

The `send_frame` function wraps the raw struct into the custom protocol format (adding headers and checksums) and pushes it to the hardware.

1. **Buffer Allocation**: It creates a temporary buffer on the stack: `uint8_t buffer[264]`.
2. **Encoding**: It serializes the data.
   - **Preamble**: `0xA5` (Start byte)
   - **Type**: `0x03` (Handshake message type)
   - **Length**: `0x0008` (Length of the struct)
   - **Payload**: The 8 bytes of the struct.
   - **CRC**: A 2-byte checksum calculated over the data.
3. **Hardware Write**: It calls `uart_write_bytes`.
   - **UART Port**: `UART_NUM_1` (Default for this link).
   - **Pins**: The signal goes out on the **TX Pin** (e.g., GPIO 4).
4. **Wait**: It calls `uart_wait_tx_done` to block until the physical electrons have left the pin.

---

## Summary of Data Flow

1. **CLI**: `zb_handshake`
2. **Logic**: `zigbee_link_send_manual_handshake()`
3. **Data**: `zb_link_handshake_t` struct created (8 bytes).
4. **Protocol**: Wrapped in frame (Header + CRC).
5. **Hardware**: Sent via UART1 TX Pin.

**What you see on the Oscilloscope/Logic Analyzer:**
You should see a burst of data on the **TX Pin**.
- Start Byte: `0xA5`
- ... Data ...
- End: CRC bytes.

**What you see in the Terminal:**
```text
I (12345) ZB_LINK: Manual handshake requested
I (12345) ZB_LINK: UART Config: TX Pin: 4, RX Pin: 5
I (12345) ZB_LINK: Sending handshake: version=1 role=HUB ...
I (12345) ZB_LINK: [TX] type=HANDSHAKE (0x03) len=8
```

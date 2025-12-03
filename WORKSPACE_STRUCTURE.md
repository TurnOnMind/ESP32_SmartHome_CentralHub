# Workspace Structure

This workspace is a "Monorepo" style collection of repositories for the Smart Home Project.

## 1. Firmware Repositories
- **`main_controller/`**: The core firmware for the ESP32-C6 Central Hub.
    - *Role:* Zigbee Coordinator / Matter Bridge / WiFi Gateway.
- **`test_assistant/`**: Firmware for the secondary ESP32-C6 used for automated testing.
    - *Role:* Simulates a user pressing buttons, or a WiFi client.
- **`zigbee_tester/`**: Firmware for the ESP32-H2.
    - *Role:* Zigbee End Device Simulator (Light bulb, Switch) to test the Hub's Zigbee stack.

## 2. Software Repositories
- **`cloud_backend/`**: Python/Node.js backend (Future).
- **`mobile_app/`**: React Native / Flutter app (Future).

## 3. Firmware Components (Updated Dec 2025)
- **`main_controller/src/cli/`**: UART Command Line Interface for debugging.
    - Features: REPL, Auto-pause logging, Zigbee status inspection.
- **`main_controller/src/connectivity/`**: Zigbee stack management.
- **`main_controller/src/drivers/`**: Hardware abstraction (LEDs, etc.).

## 4. Documentation
- **`docs/`**: High-level project documentation (Architecture, Strategy).
- **`main_controller/docs/`**: Specific implementation details for the Hub.

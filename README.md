# LoRaMessenger for ESP32-C3

LoRaMessenger is a non-blocking LoRa communication system designed for the ESP32-C3 microcontroller. It supports configurable LoRa settings, WebSocket-based communication, and a web interface for real-time monitoring and control.

## Features

- **LoRa Communication**: Send and receive messages using LoRa technology with configurable settings.
- **Web Interface**: Host a WiFi Access Point and serve a web-based UI for monitoring and controlling the device.
- **WebSocket Support**: Broadcast received messages to connected WebSocket clients.
- **Time Synchronization**: Sync time with a browser for accurate timestamps.
- **Deep Sleep Mode**: Automatically enter deep sleep after inactivity to save power.
- **Non-Blocking Design**: Ensures smooth operation without blocking the main loop.

## Hardware Requirements

- **ESP32-C3**: The microcontroller used for this project.
- **LoRa Module**: A LoRa module (e.g., SX1276/78) connected to the ESP32-C3.
- **Pin Configuration**:
  - `SCK`: GPIO 4
  - `MISO`: GPIO 5
  - `MOSI`: GPIO 6
  - `SS`: GPIO 7
  - `RST`: GPIO 3
  - `DIO0`: GPIO 2

## Software Requirements

- [PlatformIO](https://platformio.org/) for building and uploading the firmware.
- Arduino framework for ESP32-C3.

## Installation

1. Clone this repository:
   ```bash
   git clone https://github.com/yourusername/LoraMessenger.git
   cd LoraMessenger
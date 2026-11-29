# ESP-IDF ESP32 SX1262 LoRa Link Test

A modular ESP-IDF project for testing a point-to-point SX1262 radio link between two Heltec WiFi LoRa 32 V4 boards. The firmware is designed around a clean `platform/` + `app/` architecture so it can later be integrated into a larger BACnet or industrial ESP32 system without rewriting the radio layer.

## Features

- ESP32-S3 target with SX1262 radio support
- Heltec WiFi LoRa 32 V4.3 GPIO wiring and KCT8103L FEM control
- Optional onboard SSD1306 OLED status display
- TX/RX role switching via menuconfig
- Packet sequence tracking, uptime reporting, RSSI, and SNR logging
- Modular layout for easier integration into larger applications

The radio is configured for 923 MHz, 125 kHz bandwidth, SF11, coding rate 4/5, preamble length 12, and CRC enabled. The V4.3 wiring is NSS GPIO8, SCK GPIO9, MOSI GPIO10, MISO GPIO11, RESET GPIO12, BUSY GPIO13, and DIO1 GPIO14; KCT8103L front-end control is on GPIO7 (power), GPIO2 (CSD), and GPIO5 (CTX). SX1262 DIO2 controls CPS.

## How it works

```text
Heltec V4 board A          SX1262 link          Heltec V4 board B
      |                                        |
      |-- TX task -> packet -> LoRa radio --->|
      |                                        |-- RX task -> log RSSI/SNR
      |-- config + GPIO + FEM control         |
```

## Hardware in action

The two Heltec WiFi LoRa 32 V4 boards running the link test:

![Two Heltec WiFi LoRa 32 V4 boards in action](docs/images/LoRa32_V4_test.jpg)

## Source Layout

The project is structured to follow the same separation pattern used in the BACnet master project so it can later be integrated into a larger ESP32 application cleanly.

```text
.
├── main/
│   ├── app/                 # Link, TX, and RX tasks
│   ├── platform/            # Radio, GPIO, and display drivers
│   ├── User_Settings.c
│   ├── User_Settings.h
│   ├── main.c
│   ├── Kconfig.projbuild
│   └── CMakeLists.txt
├── sdkconfig.defaults
├── tools/
│   └── build_idf60.ps1
└── README.md
```

### Responsibility split

- `platform/board_pins.h` — board-level GPIO mapping for the Heltec V4 radio and FEM.
- `platform/lora_hal.c` and `platform/lora_hal.h` — SPI bus setup, GPIO control, DIO1 ISR, BUSY waits, and front-end switching.
- `platform/sx1262.c` and `platform/sx1262.h` — SX1262 register operations, IRQ handling, and packet-level transfer primitives.
- `platform/display.c` and `platform/display.h` — optional onboard OLED initialization and TX/RX status updates.
- `app/lora_link.c` and `app/lora_link.h` — link initialization and high-level transmit/receive API.
- `app/lora_tx_task.c` and `app/lora_tx_task.h` — transmitter role task, sequence numbers, and periodic send timing.
- `app/lora_rx_task.c` and `app/lora_rx_task.h` — receiver role task, RSSI/SNR logging, and packet-loss detection.
- `main/User_Settings.c` and `main/User_Settings.h` — centralized radio configuration and timing defaults.
- `main.c` — application startup and firmware-role dispatch only.

## Configuration

Radio settings are centralized in `main/User_Settings.c` and `main/User_Settings.h`. The Kconfig firmware role choice selects the TX or RX task; it does not set the radio parameters.

These files contain:

- radio frequency and modulation defaults;
- packet and preamble settings;
- TX power and timeout configuration;
- transmit periodic timing;
- onboard OLED display enable state.

Relevant parameters include:

- `frequency_hz` = 923000000UL
- `bandwidth` = 125 kHz (`0x04`)
- `spreading_factor` = 11
- `coding_rate` = 4/5 (`0x01`)
- `preamble_length` = 12
- `tx_power_dbm` = 22 (SX1262 output setting, not measured antenna power)
- `packet_max_len` = 32
- `g_lora_tx_interval_ms` = 3000
- `g_lora_tx_timeout_ms` = 5000
- `g_display_enabled` = `true`

Set `g_display_enabled` to `false` in `main/User_Settings.c` to run without the onboard OLED. When disabled, the firmware skips OLED reset/I2C initialization and all TX/RX display updates; GPIO36 VEXT is still enabled during radio initialization.

Both boards must be built and flashed with matching radio settings. LoRa uses an explicit header and CRC; the sync word is not explicitly programmed by this firmware.

LDRO is selected automatically when the symbol duration is at least 16 ms. It is enabled for both SF11/BW125 (16.384 ms) and SF12/BW125 (32.768 ms).

**TX timeout:** The radio's TX timeout is fixed at 1 second in `main/app/lora_link.c`, independently of the 5-second host wait in `g_lora_tx_timeout_ms`. A 12-byte SF12/BW125 packet with the current preamble and CRC takes about 1.55 seconds on air, so the radio timeout must be increased before using that configuration. Allow additional margin for longer packets.

## Build

Use ESP-IDF 6.0.2 and select the firmware role with `idf.py menuconfig` under the `LoRa test configuration` menu.

```text
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

The project also includes a PowerShell helper matching the BACnet project convention:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\build_idf60.ps1 build
```

The configuration exposes the following role options:

- `LORA_ROLE_TRANSMITTER`
- `LORA_ROLE_RECEIVER`

The OLED is controlled independently in `main/User_Settings.c` with `g_display_enabled`, so it can be disabled without changing the transmitter/receiver role or radio configuration.

Build and flash one board as the transmitter and the other as the receiver, selecting the role before each build. The transmitter sends a 12-byte binary packet containing a 32-bit sequence number and a 32-bit uptime counter, then waits 3 seconds before the next transmission. The receiver logs the incoming sequence, uptime, RSSI, SNR, and sequence gaps. The TX sequence advances even after a send failure, so gaps can include failed transmissions as well as receive loss.

## Hardware notes

This project targets the HTIT-WB32LAF V4.3 KCT8103L FEM implementation. The older GC1109 and no-external-PA variants are not supported. Identify the board and FEM before flashing.

The firmware enables FEM power on GPIO7 and CSD on GPIO2. It drives CTX (GPIO5) low for RX with the LNA enabled and high for TX; SX1262 DIO2 automatically drives CPS. GPIO36 VEXT is active-low and is enabled even when the OLED is disabled.

The existing SX1262 TCXO setting is **3.3 V** with a 5 ms startup delay. Heltec's reference driver uses **1.8 V**, but the fitted oscillator's voltage specification has not been confirmed. Verify the oscillator specification before operating the boards; the code has not been hardware-validated for this setting.

The configured 923 MHz frequency and SX1262 output power are not guarantees of regulatory compliance or antenna-port power. Account for the FEM, antenna, and local regulations when testing.

Hardware references:

- [Heltec V4 pinmap](https://resource.heltec.cn/download/WiFi_LoRa_32_V4/Pinmap/V4_pinmap.png)
- [V4 schematic directory](https://resource.heltec.cn/download/WiFi_LoRa_32_V4/Schematic)
- [Heltec V4 hardware update log](https://wiki.heltec.org/docs/devices/open-source-hardware/esp32-series/lora-32/wifi-lora-32-v4/hardware-update-log)
- [Heltec SX126x reference driver](https://github.com/HelTecAutomation/Heltec_ESP32/blob/6ab5cf916e01b0930eaa2245323c728f849705c4/src/driver/sx126x.c)

## Documentation

The project documentation is available in the `docs/` folder, including the Heltec WiFi LoRa 32 V4 user manual.

- `docs/WiFi LoRa 32 V4 User Manual.pdf` — board reference and hardware details

This repository is structured as a reusable communication layer that can later be dropped into a larger ESP32 system, following the same `platform/`, `app/`, and `main.c` conventions used in the BACnet master project.

The overall intent is to keep hardware bindings, radio logic, application tasks, and user configuration separated so the project can evolve into a subsystem that is easy to integrate without rewriting the core radio layer.

Product link:
https://th.aliexpress.com/item/1005010112476578.html
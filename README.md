# ESP32 Ultrasonic Radar with Web Interface

A real-time ultrasonic radar built with an **ESP32 DevKit V1**, an **HC-SR04** ultrasonic sensor, and an **SG90** servomotor. The ESP32 hosts its own Wi-Fi Access Point (`ESP32-Radar`) and serves an interactive HTML5 Canvas radar dashboard directly in your browser—no external router, app, or internet connection required.


## Demo & Setup Photos

| Hardware Setup | Radar Web Interface |
| :---: | :---: |
|<img width="1391" height="1855" alt="hardware-setup" src="https://github.com/user-attachments/assets/498c327a-2a73-446b-8bda-72033b16c938" /> | <img width="887" height="622" alt="radar_ui" src="https://github.com/user-attachments/assets/94d9b51f-aead-4901-a5ae-15d13c3bd595" /> |

 

## Features
- **Live 180° sweep** displayed on a dark-green HTML5 Canvas radar with fading red target trails.
- **Built-in Wi-Fi Access Point** (`ESP32-Radar`) for instant connection from any phone or laptop.
- **Interactive web controls**: Pause/resume scanning (`STOP` / `START`) and switch detection range (`50`, `100`, `150`, or `200 cm`).
- **3.3V-safe ECHO wiring** using a simple 3-resistor voltage divider to protect the ESP32 GPIO from the HC-SR04's 5V output.

## Hardware Required
- **ESP32 DevKit V1** (ESP-WROOM-32, CP2102 USB-to-UART)
- **HC-SR04** ultrasonic distance sensor
- **SG90** (or MG90S) micro servomotor
- **3 × 1 kΩ resistors** (for the ECHO voltage divider)
- Breadboard and jumper wires
- **USB-A to USB-C data cable** (recommended over USB-C to USB-C; see Troubleshooting below)

## Wiring Guide

| Component | Pin | ESP32 / Breadboard Connection |
| :--- | :--- | :--- |
| **Power Rail** | `+` / `-` | `VIN` (5V) / `GND` |
| **SG90 Servo** | VCC (Red) | Breadboard `+` (5V) |
| **SG90 Servo** | GND (Brown/Black) | Breadboard `-` (GND) |
| **SG90 Servo** | Signal (Orange/Yellow) | `D13` |
| **HC-SR04** | VCC | Breadboard `+` (5V) |
| **HC-SR04** | GND | Breadboard `-` (GND) |
| **HC-SR04** | TRIG | `D5` |
| **HC-SR04** | ECHO | Voltage divider → `D18` |

### ECHO Voltage Divider (5V → ~3.3V)
The HC-SR04 outputs **5V** on the `ECHO` pin, while ESP32 GPIOs are **3.3V logic**. Use three **1 kΩ resistors** in series as shown below:

```text
ECHO (5V) ──[ 1kΩ ]──┬──[ 1kΩ ]──[ 1kΩ ]── GND
                     │
                     └──► D18 (ESP32, ~3.3V)
```

## Setup

1. Download the Silicon Labs CP210x Universal Windows Driver, extract the folder, right-click `silabser.inf`, and hit Install.
2. Open Arduino IDE, go to File -> Preferences, and paste this URL under Additional Boards Manager URLs:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Open Boards Manager, search for `esp32`, and install **esp32 by Espressif Systems**.
4. Open Library Manager, search for `ESP32Servo`, and install it.
5. Under Tools -> Board, pick **ESP32 Dev Module**. Under Tools -> Port, pick the new COM port that showed up for your board.
6. Hit Upload.

## How to View & Use

1. On your phone or laptop, connect to the **ESP32-Radar** Wi-Fi network. 
2. Open a browser and go to `http://192.168.4.1`. Make sure it starts with `http` and not `https`. If you are on a phone and it refuses to load, turn off mobile data for a second.
3. Put your hand or an object in front of the sensor to see red dots show up on the sweep. You can switch the range between 50, 100, 150, and 200 cm.
4. Click **STOP** on the page to pause the scan, or just unplug the USB cable to turn it off. The code stays saved on the board.


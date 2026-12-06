<div align="center">

# 📡 ESP32 Radar Scanner

**A servo-mounted ultrasonic radar with a live OLED display and a proximity alert buzzer.**

![Platform](https://img.shields.io/badge/platform-ESP32-blue?style=flat-square)
![Framework](https://img.shields.io/badge/framework-Arduino-00979D?style=flat-square&logo=arduino&logoColor=white)
![Simulator](https://img.shields.io/badge/simulator-Wokwi-green?style=flat-square)
![Language](https://img.shields.io/badge/language-C%2B%2B-orange?style=flat-square)
![License](https://img.shields.io/badge/license-MIT-lightgrey?style=flat-square)

[**▶ Run it live on Wokwi**]( https://wokwi.com/projects/482651120668794881)

<br>

![Radar scanner running in Wokwi](screenshot.png)

</div>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Hardware](#hardware)
- [Wiring](#wiring)
- [How It Works](#how-it-works)
- [Getting Started](#getting-started)
- [Configuration](#configuration)
- [Serial Output](#serial-output)
- [Troubleshooting](#troubleshooting)
- [Roadmap](#roadmap)
- [License](#license)

---

## Overview

This project turns an ESP32, an HC-SR04 ultrasonic sensor and a hobby servo into a small scanning radar. The servo sweeps the sensor through an arc, a distance is measured at every step, and an SSD1306 OLED draws a radar-style view with the current angle and distance. When an object comes inside the alert zone, a buzzer beeps faster the closer the object gets.

It is built and tested in the [Wokwi](https://wokwi.com) simulator, so it can be run in a browser with no hardware.

## Features

- **Sweeping scan:** servo moves 15° → 165° and back, measuring at every 2° step
- **Radar display:** range arcs, sweep line, detected-object marker, live angle and distance on a 128×64 OLED
- **Proximity alert:** buzzer sounds only inside a configurable distance (30 cm by default)
- **Distance-scaled beeping:** beep rate increases as the object gets closer
- **Non-blocking buzzer logic:** alerts never pause the sweep
- **Serial telemetry:** every reading is printed as `angle,distance.` for logging or plotting
- **Easy tuning:** all thresholds are constants at the top of the sketch

## Hardware

| Component | Qty | Notes |
|---|---|---|
| ESP32 DevKit | 1 | Arduino-ESP32 core 3.x |
| HC-SR04 ultrasonic sensor | 1 | 5 V part, see the [note on real hardware](#running-on-real-hardware) |
| SG90 micro servo | 1 | Sweeps the sensor |
| SSD1306 OLED, 128×64, I²C | 1 | Address `0x3C` |
| Passive buzzer | 1 | Driven with PWM tones |

## Wiring

| Component | Pin | ESP32 |
|---|---|---|
| HC-SR04 | TRIG | GPIO 18 |
| HC-SR04 | ECHO | GPIO 5 |
| Servo | Signal | GPIO 13 |
| Buzzer | + | GPIO 19 |
| OLED | SDA | GPIO 21 |
| OLED | SCL | GPIO 22 |

All grounds are common. The full circuit is in [`diagram.json`](diagram.json).

## How It Works

```mermaid
flowchart LR
    A[Move servo<br/>to next angle] --> B[Trigger HC-SR04<br/>and read echo]
    B --> C[Convert echo time<br/>to distance in cm]
    C --> D[Redraw OLED radar<br/>angle, distance, marker]
    C --> E{Inside<br/>alert zone?}
    E -- Yes --> F[Beep, faster<br/>when closer]
    E -- No --> G[Buzzer silent]
    D --> A
    F --> A
    G --> A
```

**Distance:** the ESP32 sends a 10 µs pulse on TRIG and times the pulse on ECHO. Distance in cm is `echo_time_µs × 0.034 / 2`. A 30 ms timeout is used, and a missing echo is reported as no object.

**Buzzer:** the buzzer is driven by the ESP32's LEDC (PWM) hardware and is attached before the servo so the two never compete for PWM resources. Silence is a 0 Hz tone. Beeps are timed with `millis()`, so the sweep is never blocked.

| Distance to object | Buzzer |
|---|---|
| Farther than `alertDistance` | Silent |
| Between `minAlertDistance` and `alertDistance` | Beeping, gap shrinks from 300 ms to 60 ms as the object gets closer |
| No echo | Silent |

## Getting Started

### Run in Wokwi

1. Open the [Wokwi project]( https://wokwi.com/projects/482651120668794881).
2. Press the green **Play** button.
3. Click once inside the simulator so the browser allows audio.
4. Drag the **HC-SR04** distance slider. The OLED distance follows it, and the buzzer sounds at 30 cm or less.

### Run locally in Wokwi's VS Code extension or PlatformIO

1. Clone the repo:
   ```bash
   git clone https://github.com/mitrajitdixit-svg/esp32-radar-scanner.git
   ```
2. Install the libraries in [`libraries.txt`](libraries.txt):
   - Adafruit GFX Library
   - Adafruit SSD1306
   - ESP32Servo
3. Build and upload `sketch.ino` to an ESP32 (Arduino-ESP32 core 3.x).

### Running on real hardware

The HC-SR04 runs on 5 V and its ECHO output is also 5 V. The ESP32's inputs are **3.3 V only**, so put a voltage divider on the ECHO line (for example 1 kΩ and 2 kΩ) before connecting it to GPIO 5.

## Configuration

All settings are constants at the top of `sketch.ino`:

| Constant | Default | Description |
|---|---|---|
| `maxDistance` | `100` | Farthest distance (cm) drawn on the radar display |
| `alertDistance` | `30` | Buzzer sounds at or closer than this (cm) |
| `minAlertDistance` | `2` | Readings below this are ignored as noise (cm) |
| `beepFreq` | `2000` | Buzzer tone frequency (Hz) |

Pin assignments (`trigPin`, `echoPin`, `servoPin`, `buzzerPin`) are defined just above them.

## Serial Output

At 115200 baud, one line is printed per measurement:

```
15,176.
17,176.
19,24.
```

Format: `angle,distance.` where distance is in cm, and `999` means no echo was received.

## Troubleshooting

| Problem | Fix |
|---|---|
| No buzzer sound in Wokwi | Click inside the simulator once; browsers block audio until you interact with the page |
| `ledcAttach was not declared` | You are on an older ESP32 core. Update to core 3.x, or use `ledcSetup` / `ledcAttachPin` instead |
| OLED shows `Dist:--` | No echo was received. Check TRIG/ECHO wiring and the distance slider |
| Build error on line 1 with `#const` | A stray `#` was typed before `const`. Remove it |
| Servo jitters while buzzer plays | Make sure the buzzer is attached before the servo in `setup()` |

## Roadmap

- [x] Servo sweep with distance measurement
- [x] OLED radar display with live angle and distance
- [x] Distance-scaled proximity buzzer
- [ ] Persistent radar trail that remembers detections across the sweep
- [ ] Target tracking: lock onto and report the closest object
- [ ] Left / center / right direction alerts
- [ ] Live web dashboard driven by the serial data
- [ ] Physical build on real hardware

## License

Released under the [MIT License](LICENSE).

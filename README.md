# ESP32 Smart Greenhouse IoT

![Status](https://img.shields.io/badge/Status-Planned%20(Architecture%20%26%20Starter%20Firmware)-blue)
![MCU](https://img.shields.io/badge/MCU-ESP32-green)
![Framework](https://img.shields.io/badge/Framework-Arduino%20%2F%20PlatformIO-orange)
![Category](https://img.shields.io/badge/Category-IoT%20Automation-lightgrey)

A planned **ESP32-based IoT smart greenhouse automation blueprint** designed to regulate ventilation automatically, monitor irrigation water levels, protect against storms/vibrations, and report live environmental telemetry over Wi-Fi.

> **Status Note:** This repository contains the finalized architecture, pinout specification, PlatformIO configuration, and starter non-blocking firmware blueprint. Physical bench validation and cloud/MQTT dashboard integration are upcoming roadmap steps.

---

## System Architecture

```mermaid
flowchart TD
    DHT[DHT22<br/>Temp & Humidity] --> ESP[ESP32 DevKit v1]
    US[HC-SR04<br/>Tank Water Level] --> ESP
    TILT[Tilt / Vibration Sensor<br/>Storm Protection] --> ESP
    ESP --> SERVO[SG90 Servo<br/>Ventilation Flap]
    ESP --> LCD[16x2 I2C LCD<br/>Local Status Display]
    ESP --> LED[Alert LED / Relay<br/>Pump & Warnings]
    ESP -.->|Planned| CLOUD[Wi-Fi / MQTT Dashboard]
```

---

## Sensor-to-Actuator Matrix

| Input / Subsystem | Function | Automated Action |
|---|---|---|
| **DHT22 Sensor** | Ambient temperature & humidity | Opens roof vent (`90°`) with hysteresis when `T >= 26°C` or `RH >= 75%` |
| **HC-SR04 Ultrasonic** | Irrigation tank water level | Displays tank depth and raises `LOW WATER` alert when distance exceeds threshold |
| **Vibration / Tilt Sensor** | Storm & tip-over safety | Highest-priority override: closes vent (`0°`) and flashes warning LED |
| **16×2 I2C LCD** | Local readout | Displays live temperature, humidity, vent state, tank distance, and alerts |
| **Wi-Fi / NTP *(Planned)*** | Scheduling & telemetry | Periodic JSON telemetry via MQTT/REST and scheduled irrigation triggers |

---

## ESP32 GPIO Pinout

| Module | ESP32 Pin | Interface |
|---|---|---|
| DHT22 Data | `GPIO 4` | Digital 1-Wire |
| SG90 Servo PWM | `GPIO 13` | PWM (`ESP32Servo`) |
| HC-SR04 Trigger | `GPIO 18` | Digital Output |
| HC-SR04 Echo | `GPIO 19` | Digital Input *(use 5V→3.3V divider)* |
| Storm / Tilt Sensor | `GPIO 34` | Digital Input |
| Alert LED / Pump Trigger | `GPIO 2` | Digital Output |
| 16×2 I2C LCD | `GPIO 21` (SDA), `GPIO 22` (SCL) | I2C (`0x27` / `0x3F`) |

---

## Getting Started (PlatformIO)

```bash
git clone https://github.com/Mert712/esp32-smart-greenhouse-iot.git
cd esp32-smart-greenhouse-iot
pio run
```

To flash onto an ESP32 DevKit v1 and monitor serial telemetry:

```bash
pio run --target upload && pio device monitor -b 115200
```

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for hysteresis rules and the planned telemetry payload format.

---

## Development Roadmap

- [x] Define sensor-to-actuator matrix and control priorities
- [x] Create PlatformIO configuration and starter non-blocking firmware
- [ ] Assemble breadboard prototype and verify DHT22 / HC-SR04 / Servo calibration
- [ ] Add DS3231 / NTP scheduled irrigation relay control
- [ ] Implement Wi-Fi provisioning and MQTT JSON telemetry publisher
- [ ] Build lightweight web dashboard for remote monitoring & history charts

---

## Author

- **Esat Mert Sayıcı** — [@Mert712](https://github.com/Mert712)

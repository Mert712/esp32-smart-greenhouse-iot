# System Architecture & Control Rules

## Control Priority Hierarchy

1. **Storm / Tilt Override (Highest Priority):**
   When the vibration/tilt sensor (`GPIO 34`) triggers, the servo immediately closes the ventilation flap (`0°`) to protect crops and hardware, and the alert LED activates.
2. **Climate Regulation (DHT22):**
   Uses **hysteresis** to avoid mechanical jitter around threshold temperatures:
   - Open vent (`90°`) when `T >= 26.0°C` **or** `RH >= 75%`.
   - Close vent (`0°`) when `T <= 24.5°C` **and** `RH < 70%`.
3. **Water Tank Level Monitoring (HC-SR04):**
   Mounted on the top lid of the irrigation tank pointing downward. Larger measured distance indicates less water remaining:
   - Trigger `LOW WATER` warning when `distance >= 22.0 cm`.

## Planned Wi-Fi & Telemetry Layer

In the next phase, the ESP32 will publish JSON telemetry periodically over MQTT or HTTPS REST to a lightweight backend:

```json
{
  "device": "greenhouse-node-01",
  "temperature_c": 25.4,
  "humidity_pct": 62.0,
  "tank_distance_cm": 11.2,
  "vent_open": false,
  "storm_alert": false,
  "low_water_alert": false
}
```

Scheduled irrigation windows will use **NTP** synchronization (or an external DS3231 RTC module) to trigger a MOSFET-driven mini pump safely.

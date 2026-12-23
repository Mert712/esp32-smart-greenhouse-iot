/**
 * ESP32 Smart Greenhouse IoT — Starter Firmware Blueprint
 * Status: Planned architecture awaiting physical bench testing & Wi-Fi dashboard integration.
 *
 * Modules:
 *  - DHT22 (GPIO 4): Temperature & humidity sensing for automated roof ventilation
 *  - HC-SR04 (TRIG 18 / ECHO 19): Irrigation water tank level monitoring
 *  - SG90 Servo (GPIO 13): Greenhouse ventilation flap actuator (0 deg closed / 90 deg open)
 *  - Vibration / Tilt Switch (GPIO 34): Storm safety override (closes vent immediately)
 *  - 16x2 I2C LCD (SDA 21 / SCL 22, addr 0x27): Local status readout
 *  - Status LED / Relay (GPIO 2): Scheduled irrigation / low-water warning indicator
 */

#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>

// Pin Definitions
static constexpr uint8_t PIN_DHT22       = 4;
static constexpr uint8_t PIN_SERVO_VENT  = 13;
static constexpr uint8_t PIN_TRIG        = 18;
static constexpr uint8_t PIN_ECHO        = 19;
static constexpr uint8_t PIN_STORM_SENSE = 34; // Digital input from tilt/vibration sensor
static constexpr uint8_t PIN_LED_ALERT   = 2;
static constexpr uint8_t PIN_I2C_SDA     = 21;
static constexpr uint8_t PIN_I2C_SCL     = 22;

// Threshold Configuration
static constexpr float TEMP_OPEN_VENT_C       = 26.0f;
static constexpr float TEMP_CLOSE_VENT_C      = 24.5f; // Hysteresis prevents rapid toggling
static constexpr float HUMIDITY_OPEN_VENT_PCT = 75.0f;
static constexpr float TANK_EMPTY_DIST_CM     = 22.0f; // Greater distance = lower water level
static constexpr int   VENT_CLOSED_ANGLE      = 0;
static constexpr int   VENT_OPEN_ANGLE        = 90;

// Non-blocking Timing Intervals (ms)
static constexpr unsigned long SENSOR_INTERVAL_MS = 2500UL;

DHT dht(PIN_DHT22, DHT22);
Servo ventServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

bool ventOpen = false;
bool stormAlert = false;
bool lowWaterAlert = false;
unsigned long lastSampleMs = 0;

float readDistanceCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  const unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);
  if (duration == 0) {
    return -1.0f; // Timeout / no echo
  }
  return (duration * 0.0343f) / 2.0f;
}

void setVentState(bool open) {
  ventOpen = open;
  ventServo.write(open ? VENT_OPEN_ANGLE : VENT_CLOSED_ANGLE);
}

void updateDisplay(float tempC, float humidity, float tankDistCm) {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (stormAlert) {
    lcd.print("STORM! VENT SHUT");
  } else if (isnan(tempC) || isnan(humidity)) {
    lcd.print("DHT22 Read Error");
  } else {
    lcd.printf("T:%.1fC H:%.0f%% %s", tempC, humidity, ventOpen ? "OPN" : "CLS");
  }

  lcd.setCursor(0, 1);
  if (lowWaterAlert) {
    lcd.print("ALERT: LOW WATER");
  } else if (tankDistCm < 0.0f) {
    lcd.print("Tank: No Echo");
  } else {
    lcd.printf("Tank D:%.1f cm", tankDistCm);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_STORM_SENSE, INPUT);
  pinMode(PIN_LED_ALERT, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  digitalWrite(PIN_LED_ALERT, LOW);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Greenhouse");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  dht.begin();
  ventServo.attach(PIN_SERVO_VENT);
  setVentState(false);

  delay(1000);
}

void loop() {
  const unsigned long now = millis();
  if (now - lastSampleMs < SENSOR_INTERVAL_MS) {
    return;
  }
  lastSampleMs = now;

  const float tempC = dht.readTemperature();
  const float humidity = dht.readHumidity();
  const float tankDistCm = readDistanceCm();

  stormAlert = (digitalRead(PIN_STORM_SENSE) == HIGH);
  lowWaterAlert = (tankDistCm >= TANK_EMPTY_DIST_CM);

  // Storm/tilt protection has highest priority
  if (stormAlert) {
    setVentState(false);
  } else if (!isnan(tempC) && !isnan(humidity)) {
    if (tempC >= TEMP_OPEN_VENT_C || humidity >= HUMIDITY_OPEN_VENT_PCT) {
      setVentState(true);
    } else if (tempC <= TEMP_CLOSE_VENT_C && humidity < (HUMIDITY_OPEN_VENT_PCT - 5.0f)) {
      setVentState(false);
    }
  }

  digitalWrite(PIN_LED_ALERT, (stormAlert || lowWaterAlert) ? HIGH : LOW);
  updateDisplay(tempC, humidity, tankDistCm);

  Serial.printf("[Telemetry] T=%.1fC H=%.1f%% TankDist=%.1fcm Vent=%s Storm=%d LowWater=%d\n",
                tempC, humidity, tankDistCm, ventOpen ? "OPEN" : "CLOSED", stormAlert, lowWaterAlert);
}

/*
 * ESP32 BME280 Weather Node (MQTT)
 * --------------------------------
 * Reads a Bosch BME280 (temperature + relative humidity + barometric
 * pressure) over I2C and publishes all three to an MQTT broker as a
 * compact JSON payload every 30 seconds.
 *
 * The BME280 adds barometric pressure over the DHT22 / SHT31 environmental
 * samples, making it the standard three-in-one weather-station front end.
 * This is the sensor of choice for microclimate and weather-monitoring
 * prototypes.
 *
 * Required libraries (install via Library Manager):
 *   - "PubSubClient" by Nick O'Leary
 *   - "Adafruit BME280 Library" by Adafruit
 *   - "Adafruit Unified Sensor" by Adafruit (dependency)
 *   - "Adafruit BusIO" by Adafruit (dependency)
 *
 * Wiring (I2C):
 *   BME280 VIN -> ESP32 3V3
 *   BME280 GND -> ESP32 GND
 *   BME280 SCL -> ESP32 GPIO22 (SCL)
 *   BME280 SDA -> ESP32 GPIO21 (SDA)
 *
 *   Default I2C address is 0x76. Many purple GY-BME280 breakouts use 0x77.
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Fill in WiFi + MQTT broker details.
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * Sample MQTT payload:
 *   {"temp_c":24.53,"hum_pct":58.21,"pressure_hpa":1013.25,"uptime_s":120}
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <Adafruit_BME280.h>
#include "config.h"

const uint32_t PUBLISH_INTERVAL_MS = 30 * 1000UL;

// Default BME280 I2C address. Change to 0x77 if your module uses it.
const uint8_t BME280_I2C_ADDR = 0x76;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_BME280 bme;

bool haveBME = false;

void connectWiFi() {
  Serial.print(F("[wifi] connecting to "));
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("[wifi] IP: "));
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  while (!mqtt.connected()) {
    Serial.print(F("[mqtt] connecting... "));
    bool ok = strlen(MQTT_USER) > 0
      ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)
      : mqtt.connect(MQTT_CLIENT_ID);
    if (ok) {
      Serial.println(F("ok"));
    } else {
      Serial.print(F("failed state="));
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin();

  // Try the default 0x76; fall back to 0x77 for the common purple breakouts.
  haveBME = bme.begin(BME280_I2C_ADDR) || bme.begin(0x77);
  if (haveBME) {
    Serial.println(F("[bme280] found"));
  } else {
    Serial.println(F("[bme280] NOT FOUND -- check wiring / address"));
  }

  connectWiFi();
}

void loop() {
  static uint32_t lastPublish = 0;

  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  uint32_t now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS || lastPublish == 0) {
    float t = NAN;
    float h = NAN;
    float p = NAN;
    if (haveBME) {
      t = bme.readTemperature();          // degC
      h = bme.readHumidity();             // %RH
      p = bme.readPressure() / 100.0F;    // Pa -> hPa
    }

    char buf[128];
    if (!isnan(t) && !isnan(h) && !isnan(p)) {
      snprintf(buf, sizeof(buf),
               "{\"temp_c\":%.2f,\"hum_pct\":%.2f,\"pressure_hpa\":%.2f,\"uptime_s\":%lu}",
               t, h, p, (unsigned long)(now / 1000UL));
    } else {
      // Sensor missing or read failed -- still emit a heartbeat.
      snprintf(buf, sizeof(buf),
               "{\"error\":\"bme280_read_failed\",\"uptime_s\":%lu}",
               (unsigned long)(now / 1000UL));
    }

    Serial.print(F("[mqtt] "));
    Serial.println(buf);
    mqtt.publish(MQTT_TOPIC, buf);

    lastPublish = now;
  }

  delay(50);
}

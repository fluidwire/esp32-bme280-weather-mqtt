# esp32-bme280-weather-mqtt — publish temperature, humidity and pressure from a BME280 over MQTT

IoT example by [Fluidwire](https://fluidwire.com/).

Sample sketch for an ESP32 dev board that reads a **Bosch BME280** (temperature, relative humidity and barometric pressure) over I2C and publishes all three to an MQTT broker as a compact JSON message every 30 seconds.

The BME280 is the standard three-in-one environmental sensor — it adds barometric **pressure** over the DHT22 in the flagship [esp32-mqtt-publisher](https://github.com/fluidwire/esp32-mqtt-publisher) and the [esp32-sht31-mqtt](https://github.com/fluidwire/esp32-sht31-mqtt) samples, making it the go-to weather-station front end for microclimate monitoring.

## What it does

Every 30 seconds it reads temperature, humidity and pressure from the BME280 and publishes a single JSON payload to one MQTT topic. If the sensor is missing or a read fails, it still emits a heartbeat message so you can tell the node is alive.

## Required hardware

- 1x ESP32 dev board
- 1x BME280 breakout (e.g. Adafruit BME280, or a generic GY-BME280 module)
- An MQTT broker (local Mosquitto, or a public test broker like `broker.hivemq.com`)
- A 2.4 GHz WiFi network

## Required libraries

Install via Library Manager:

- **PubSubClient** by Nick O'Leary
- **Adafruit BME280 Library** by Adafruit
- **Adafruit Unified Sensor** by Adafruit (dependency)
- **Adafruit BusIO** by Adafruit (dependency)

## Wiring (I2C)

| BME280 pin | ESP32 pin |
|------------|-----------|
| VIN        | 3V3       |
| GND        | GND       |
| SCL        | GPIO22    |
| SDA        | GPIO21    |

Default I2C address is **0x76**. Many purple GY-BME280 breakouts use **0x77** — the sketch tries both automatically.

> Note: the **BMP280** (no humidity) looks identical but reports only temperature and pressure. This sketch expects the **BME280**.

## Setup

1. Copy `config.h.example` → `config.h`. Fill in your WiFi + MQTT broker details.
2. Wire the BME280 to the I2C pins above.
3. Flash. Open the Serial Monitor at **115200 baud**.

## Expected serial output

```
[bme280] found
[wifi] connecting to my-network
....
[wifi] IP: 192.168.1.42
[mqtt] connecting... ok
[mqtt] {"temp_c":24.53,"hum_pct":58.21,"pressure_hpa":1013.25,"uptime_s":0}
[mqtt] {"temp_c":24.55,"hum_pct":58.18,"pressure_hpa":1013.22,"uptime_s":30}
```

Subscribe from your machine to watch the data arrive:

```
mosquitto_sub -h broker.hivemq.com -t fluidwire/demo/bme280
```

## Troubleshooting

- **`[bme280] NOT FOUND`** — check the SDA/SCL wiring and the I2C address. Most Adafruit modules are 0x76; many generic purple breakouts are 0x77 (the sketch tries both).
- **Humidity always reads 0 or `nan`** — you probably have a **BMP280**, not a BME280. The BMP280 has no humidity channel.
- **`failed state=-2`** on MQTT — the broker host/port is wrong or unreachable. `-2` is a network/connection failure.
- **Pressure looks far from ~1013 hPa** — that's normal; absolute pressure varies with altitude. Subtract your elevation offset if you want sea-level-equivalent pressure.

## Security note

This sketch keeps your WiFi and MQTT credentials in `config.h`, which is `.gitignore`'d — it never gets committed. Only `config.h.example` ships in the repo. Never hardcode real SSID/password into the `.ino`. For a public broker, anyone subscribed to your topic can see the data; use a private broker with `MQTT_USER`/`MQTT_PASSWORD` (and TLS — see [esp32-mqtt-tls-secure](https://github.com/fluidwire/esp32-mqtt-tls-secure)) for anything sensitive.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — happy to help.

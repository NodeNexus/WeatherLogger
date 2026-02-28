# Weather logger

Logs the weather to its own memory every minute, and hands you the file when you want it.

**[Try it in your browser](https://nodenexus.github.io/WeatherLogger/)**

[![Weather logger, shown in its browser demo](https://nodenexus.github.io/WeatherLogger/preview.png)](https://nodenexus.github.io/WeatherLogger/)

## What it does

- Stores temperature, humidity and pressure once a minute, whether or not anyone is watching.
- Draws the last hour of temperature on its page.
- Takes the date and time from your phone when you open the page, so no internet is needed.
- Downloads as a CSV file. About a week fits, plus the week before it.

## Parts

- ESP32 dev board
- BME280 module (I²C)

## Wiring

| Part | Pin | Board |
|---|---|---|
| BME280 | SDA | GPIO21 |
| BME280 | SCL | GPIO22 |

BME280 to 3.3 V and GND.

## Build it

1. Open `WeatherLogger.ino` in the Arduino IDE and change `AP_PASSWORD` near the top (8 characters or more).
2. Choose the board **ESP32 Dev Module** and upload.
3. Join the Wi-Fi network `Weather-ESP32` with your phone and open <http://192.168.4.1>.

Libraries, from the Arduino Library Manager: ESP Async WebServer 3.12.1, Async TCP 3.6.1, ArduinoJson 7.4.3, Adafruit BME280 Library 2.3.0, Adafruit Unified Sensor 1.2.0, Adafruit BusIO 1.17.4.

## Using it

The CSV columns are `time`, `uptime_s`, `temperature_c`, `humidity_pct` and `pressure_hpa`. Rows written before anyone opened the page have an empty `time`, because the board did not know it yet.

## Settings

At the top of `WeatherLogger.ino`:

| Setting | Default | What it does |
|---|---|---|
| `LOG_MS` | 60000 | Time between rows. |
| `MAX_LOG_BYTES` | 512 KB | When the log reaches this size it becomes the old log and a new one starts. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- The clock is lost when the power goes. Open the page once afterwards to set it again.

## Licence

[MIT](LICENSE)

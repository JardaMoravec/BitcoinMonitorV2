# thermarium-client

ESP8266-based Wi‑Fi thermometer with an SSD1306 OLED display and DS18B20 temperature sensor(s). The device displays live status/temperatures and pushes measurements over HTTPS to a server.

## Features
- DS18B20 temperature readings via OneWire/DallasTemperature
- SSD1306 128×64 I2C OLED (Adafruit GFX/SSD1306)
- On‑device status messages: Wi‑Fi Connecting/Connected, ONLINE/OFFLINE, temperatures
- HTTPS JSON POST to backend (`/measurements`) with per‑sensor token
- Sends only meaningful changes (threshold and sanity checks)
- Proper degree symbol rendering on OLED (CP437 mapping)

## Hardware
- Board: ESP8266 ESP‑12E / NodeMCU (IDEASPARK variant)
- Display: 0.96" 128×64 I2C OLED (SSD1306, address 0x3C)
- Sensors: DS18B20 (one or more; project currently configured for 1)

### Default Pinout
- I2C SDA: GPIO12 (D6)
- I2C SCL: GPIO14 (D5)
- OneWire (DS18B20 data): GPIO5 (D1)
- Power: 3.3V and GND
- DS18B20: 4.7k pull‑up resistor from DATA to 3.3V

## Configuration
Edit the following files before building:

- src/config.h
  - `WIFI_SSID`, `WIFI_PASSWORD`: your Wi‑Fi credentials
  - `SERVER_HOST`, `SERVER_PORT`: backend endpoint
  - I2C pins and OLED address (`OLED_ADDRESS`, default 0x3C)
  - Timing (`MEASUREMENT_INTERVAL`, `WIFI_RETRY_DELAY`)
  - Thresholds (`TEMP_CHANGE_THRESHOLD`, `TEMP_MAX_CHANGE`)

- src/config.cpp
  - `SENSOR_TOKENS[]`: tokens for each sensor in the order detected

## Display Behavior
- On boot: welcome message (“Wifi Therm”, “jmoravec.cz”)
- Wi‑Fi connection: shows “WiFi / Connecting…” then “WiFi / Connected!”
- Top line: ONLINE/OFFLINE depending on connectivity
- Temperatures:
  - 1 sensor → large font centered on screen
  - 2+ sensors → compact list layout
- Degree symbol is rendered via CP437 (`display.cp437(true)` + `display.write(248)`) for reliable output

## Backend API
- Method: HTTPS POST
- URL: `https://<SERVER_HOST>/measurements`
- Body: JSON array of measurement objects

Example payload:
```json
[
  {"token": "term17erw891r", "temperature": 22.13}
]
```

The device only sends entries for sensors whose value changed beyond `TEMP_CHANGE_THRESHOLD` and within the `TEMP_MAX_CHANGE` sanity window.

## Build & Upload (PlatformIO)
Requirements are managed via PlatformIO. The project already includes library dependencies in `platformio.ini`.

Common commands:

```bash
# Build
pio run

# Upload firmware
pio run -t upload

# Open serial monitor (match monitor_speed in platformio.ini)
pio device monitor
```

## Project Structure
- platformio.ini – PlatformIO environment and dependencies
- src/
  - main.cpp – application entry point
  - config.h / config.cpp – credentials, pins, timing, tokens
  - display.h / display.cpp – OLED rendering and messages
  - network.h / network.cpp – Wi‑Fi and HTTPS POST
  - temperature.h / temperature.cpp – DS18B20 handling, thresholds
- lib/ – optional local libraries
- include/, test/ – PlatformIO scaffolding

## Troubleshooting
- OLED shows nothing:
  - Confirm wiring and pins (SDA GPIO12, SCL GPIO14)
  - Check I2C address scan in Serial Monitor (should find 0x3C)
  - Ensure SSD1306 libraries are used (see `platformio.ini`)
- Garbled °C symbol:
  - `display.cp437(true)` must be called after `display.begin()`
  - Use `display.write((uint8_t)248)` for the degree symbol
- No readings sent:
  - Verify `SENSOR_TOKENS[]` on the server side
  - Confirm Wi‑Fi connectivity (ONLINE on display)
- DS18B20 not detected:
  - Check 4.7k pull‑up and wiring
  - Verify `ONE_WIRE_BUS` pin in `src/config.h`

## Notes
- The project is currently configured for one sensor (`MAX_SENSORS 1`). To expand, adjust the constant and provide extra tokens in `SENSOR_TOKENS[]`.
- The app avoids sending obviously faulty jumps and tiny fluctuations to reduce traffic and noise.

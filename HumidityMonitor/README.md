# HumidityMonitor

ESP32 firmware for monitoring room temperature and relative humidity with an ASAIR AM2302 (DHT22) sensor.

The device publishes readings to an MQTT broker. Domoticz consumes the MQTT data independently.

## Hardware

- ESP32-S3 development board with 16 MB flash and 8 MB octal PSRAM (N16R8)
- ASAIR AM2302 / DHT22, four-pin sensor
- 4.7 kOhm to 10 kOhm pull-up resistor between DATA and 3.3 V

### Wiring

With the sensor grille facing you and pins pointing down:

| Sensor pin | Signal | ESP32 |
| --- | --- | --- |
| 1 | VCC | 3V3 |
| 2 | DATA | GPIO 4 |
| 3 | NC | Not connected |
| 4 | GND | GND |

Check the pinout of your specific sensor before wiring.

## Software

- C++17 with the Arduino framework for ESP32-S3
- PlatformIO
- Adafruit DHT sensor library
- PubSubClient (sensor telemetry is published with QoS 0)

## Setup

1. Install Visual Studio Code and the PlatformIO IDE extension.
   The project targets an ESP32-S3 N16R8 module with 16 MB flash and 8 MB octal PSRAM.
2. Open the `HumidityMonitor` directory in Visual Studio Code.
3. Copy `include/Secrets.h.example` to `include/Secrets.h`.
4. Edit `Secrets.h` with the Wi-Fi credentials and MQTT broker settings.
   Use empty MQTT username and password strings if the broker does not require authentication.
5. Build and upload the firmware using PlatformIO.
6. Open the serial monitor at 115200 baud.

## MQTT topics

| Topic | Payload | Retained |
| --- | --- | --- |
| `home/model-railroad/room/temperature` | Temperature in Celsius, e.g. `24.5` | Yes |
| `home/model-railroad/room/humidity` | Relative humidity percentage, e.g. `58.4` | Yes |
| `home/model-railroad/room/status` | `online` / `offline` | Yes |

The status topic uses MQTT Last Will and Testament to publish `offline` if the client disconnects unexpectedly.

## Timing

- Sensor sampling: every 30 seconds
- MQTT publishing: every 60 seconds
- Wi-Fi reconnect interval: 10 seconds
- MQTT reconnect interval: 5 seconds

## Notes

- MQTT credentials are kept in the ignored local file `include/Secrets.h`.
- The firmware only publishes sensor readings; it does not subscribe to commands.
- Retained messages make the latest reading available to new subscribers.
- PubSubClient publishes telemetry with QoS 0. The MQTT Last Will is configured with QoS 1.

## Coding conventions

- Use TAB characters for indentation.
- Keep source lines at or below 120 columns.
- Use PascalCase for types, functions, and methods.
- Use camelCase for local variables and function parameters.
- Use `m_` plus a Hungarian type prefix and PascalCase for private class members.
- Use `m_cl` for class-type object members and `m_pcl` for pointers to class objects.
- Use `m_f` for boolean flag members.
- Place pointer and reference symbols next to the variable name.
- Keep function names and opening parentheses on the same line when wrapping declarations or calls.
- Put one argument or parameter on each continuation line, indented one additional TAB.
- Keep the closing parenthesis aligned with the function name.
- Arduino entry points `setup()` and `loop()` retain their framework-required names.
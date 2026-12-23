# HumidityMonitor Deployment and Recovery

This guide documents how to rebuild the HumidityMonitor installation from a fresh Orange Pi,
Domoticz, and ESP32 setup. It contains configuration and placeholder credentials only.

## 1. System overview

- Device: ESP32-S3 N16R8 (16 MB flash, 8 MB OPI PSRAM).
- Sensor: ASAIR AM2302 / DHT22, four-pin version.
- MQTT broker: Mosquitto running on the Orange Pi.
- Current Orange Pi address: `192.168.0.28`.
- The guide assumes the Orange Pi operating system and Domoticz application are already installed.
- Domoticz database backup, restoration, and first-time application installation are outside
  this device-integration guide and should be documented separately.
- Domoticz receives sensor updates through its MQTT Client Gateway.
- The ESP32 publishes generic MQTT topics and Domoticz JSON directly.
- No Python bridge or additional bridge service is required.

## 2. Sensor wiring

View the sensor from the front, with the grille facing you and the pins pointing down.

| Pin | Signal | Connection |
| --- | --- | --- |
| 1 | VCC | ESP32 3V3 |
| 2 | DATA | ESP32 GPIO 4 |
| 3 | NC | Leave disconnected |
| 4 | GND | ESP32 GND |

Install a 4.7 kOhm to 10 kOhm pull-up resistor between DATA and 3V3.
Check the pinout of the physical sensor before powering the circuit.

## 3. Install Mosquitto on the Orange Pi

Install the broker and command-line clients:

```bash
sudo apt update
sudo apt install mosquitto mosquitto-clients
sudo systemctl enable --now mosquitto
```

### 3.1 Create MQTT users

Create the device user. Use `-c` only when creating the password file for the first time:

```bash
sudo mosquitto_passwd -c /etc/mosquitto/passwd humidity-monitor
```

Add the Domoticz user without `-c`, preserving the existing password file:

```bash
sudo mosquitto_passwd /etc/mosquitto/passwd domoticz
```

Choose strong, separate passwords. Do not put them in this repository.

### 3.2 Configure the broker

Create `/etc/mosquitto/conf.d/iot.conf`:

```ini
listener 1883
allow_anonymous false
password_file /etc/mosquitto/passwd
acl_file /etc/mosquitto/acl
```

### 3.3 Configure access control

Create `/etc/mosquitto/acl` with the following content:

```text
user humidity-monitor
topic write home/model-railroad/room/#
topic write domoticz/in

user domoticz
topic read home/model-railroad/room/#
topic read domoticz/in
```

The ESP32 can publish sensor data and Domoticz updates. The Domoticz account can read
telemetry and the Domoticz input topic; it cannot publish through this ACL.

Set file ownership and permissions:

```bash
sudo chown root:mosquitto /etc/mosquitto/passwd /etc/mosquitto/acl
sudo chmod 640 /etc/mosquitto/passwd /etc/mosquitto/acl
```

Restart and verify Mosquitto:

```bash
sudo systemctl restart mosquitto
sudo systemctl status mosquitto --no-pager
sudo ss -lntp | grep 1883
```

The broker must listen on port `1883` on an interface reachable by the ESP32.
Port 1883 is plain MQTT without TLS in this setup; keep it on the trusted LAN and do not
forward it directly to the public Internet.

Useful diagnostics:

```bash
sudo journalctl -u mosquitto -f
```

### 3.4 Remove the obsolete bridge account, if it still exists

The final architecture does not use a Python bridge. If the old `humidity-bridge` account
was created, it can be removed with:

```bash
sudo mosquitto_passwd -D /etc/mosquitto/passwd humidity-bridge
```

Do not remove the `humidity-monitor` or `domoticz` accounts.

## 4. Configure Domoticz

### 4.1 Add the MQTT hardware

In Domoticz, open **Setup -> Hardware** and add:

- Name: `Mosquitto`.
- Type: `MQTT Client Gateway with LAN interface`.
- Data Timeout: Disabled.
- Remote Address: `192.168.0.28` (update if the Orange Pi address changes).
- Port: `1883`.
- Username: `domoticz`.
- Password: the password created for the `domoticz` MQTT user.
- Prevent Loop: True.
- Publish Topic: None.
- Topic In Prefix: `domoticz`.
- Topic Out Prefix: empty.

Important: set Topic In Prefix to `domoticz`, not `domoticz/in`. The gateway subscribes
to `domoticz/in` using that prefix.

### 4.2 Create the virtual sensor

In **Setup -> Hardware**, add a Dummy hardware device:

- Name: `VirtualSensors`.
- Type: `Dummy (Does nothing, use for virtual switches only)`.

Use **Create Virtual Sensors** and create:

- Sensor Name: `Model Railroad Room`.
- Sensor Type: `Temperature + Humidity`.

Open **Setup -> Devices** and record the new sensor IDX. The current installation uses
IDX `1`.

### 4.3 Add it to the Dashboard

Open the **Temperature** page, locate `Model Railroad Room`, and click its favorite star.
The device should then appear on the Dashboard.

## 5. Build and upload the ESP32 firmware

### 5.1 Prepare the source

Clone the repository:

```bash
git clone https://github.com/bcsanches/iot.git
```

Open the `HumidityMonitor` directory in Visual Studio Code with the PlatformIO extension.

Create the local secrets file from the committed example. In PowerShell:

```powershell
Copy-Item include\Secrets.h.example include\Secrets.h
```

Edit `include/Secrets.h` with local Wi-Fi and MQTT credentials:

```cpp
#pragma once

namespace Secrets
{
	constexpr char WIFI_SSID[] = "YOUR_WIFI_SSID";
	constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

	constexpr char MQTT_HOST[] = "192.168.0.28";
	constexpr char MQTT_USERNAME[] = "humidity-monitor";
	constexpr char MQTT_PASSWORD[] = "YOUR_MQTT_PASSWORD";
}
```

`include/Secrets.h` is ignored by Git. Never commit real credentials.

### 5.2 PlatformIO target

The default environment in `platformio.ini` is `esp32-s3-n16r8` and uses
`esp32-s3-devkitc-1` as the PlatformIO board base, with these hardware overrides:

- MCU: ESP32-S3 at 240 MHz.
- Flash: 16 MB, QIO.
- PSRAM: 8 MB, Octal OPI.
- Partition table: `default_16MB.csv`.
- Framework: Arduino.
- Language standard: C++17.
- Native USB CDC enabled with `ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=1`.

Build, upload, and open the serial monitor using PlatformIO:

```bash
pio run
pio run --target upload
pio device monitor --baud 115200
```

Use the board's native USB connector for the USB CDC serial interface. If the board does
not enter download mode automatically, start upload and, while esptool displays
`Connecting...`, hold BOOT, tap and release RST/EN, then release BOOT.

The serial monitor should show startup, Wi-Fi connection, sensor readings, and MQTT
publication messages.

## 6. MQTT message format

The ESP32 publishes these retained generic readings:

| Topic | Payload | Retained |
| --- | --- | --- |
| `home/model-railroad/room/temperature` | Temperature in Celsius | Yes |
| `home/model-railroad/room/humidity` | Relative humidity percentage | Yes |
| `home/model-railroad/room/status` | `online` / `offline` | Yes |

It also publishes a non-retained Domoticz update to `domoticz/in`:

```json
{
	"command": "udevice",
	"idx": 1,
	"nvalue": 0,
	"svalue": "25.4;50;1"
}
```

The `svalue` fields are temperature, humidity, and humidity status. Status values are
`0` Normal, `1` Comfortable, `2` Dry, and `3` Wet.

Current classification in `include/Config.h`: below 40% is Dry, 40% through 60% is
Comfortable, above 70% is Wet, and the remaining range is Normal.

The Domoticz device IDX is `DOMOTICZ_DEVICE_IDX` in `include/Config.h`. If the virtual
sensor is recreated and receives a different IDX, update this constant and re-upload
the firmware.

## 7. End-to-end verification

Subscribe on the Orange Pi before waiting for the next ESP32 publish cycle. Generic
topics are retained; `domoticz/in` is not retained, so wait for its next live message.

```bash
mosquitto_sub -h localhost -p 1883 -u domoticz -P 'PASSWORD' \
	-t 'home/model-railroad/room/#' -v
```

To inspect the Domoticz input message:

```bash
mosquitto_sub -h localhost -p 1883 -u domoticz -P 'PASSWORD' \
	-t 'domoticz/in' -v
```

Replace `PASSWORD` with the Domoticz MQTT password. Avoid recording real passwords in
shell history or shared terminal logs.

Expected Domoticz message example:

```text
domoticz/in {"command":"udevice","idx":1,"nvalue":0,"svalue":"25.4;50;1"}
```

Check the ESP32 serial output for:

```text
Sensor data published to MQTT.
Sensor data published to Domoticz.
```

Finally, verify that `Model Railroad Room` updates in Domoticz under **Temperature** and
on the Dashboard.

## 8. Troubleshooting

### ESP32 cannot connect to MQTT

- Confirm `MQTT_HOST` matches the Orange Pi LAN address.
- Confirm Mosquitto is active and listening on port `1883`.
- Check the username and password in the local `Secrets.h`.
- Inspect `sudo journalctl -u mosquitto -f` for authentication or ACL denials.

### Generic topics arrive, but `domoticz/in` does not

- Confirm the `humidity-monitor` ACL includes `topic write domoticz/in`.
- Confirm the firmware is built from the current source and uploaded.
- Subscribe to `domoticz/in` before waiting for the next publish; this topic is not retained.

### JSON arrives at Mosquitto but Domoticz does not update

- Confirm the Domoticz MQTT hardware is enabled and connected.
- Set Topic In Prefix to `domoticz` (not `domoticz/in`).
- Confirm the Domoticz account can read `domoticz/in` in the Mosquitto ACL.
- Confirm `DOMOTICZ_DEVICE_IDX` matches the virtual sensor IDX.
- Confirm the virtual sensor type is `Temperature + Humidity`.

### No serial output

- Use 115200 baud.
- The firmware enables native USB CDC at boot.
- Press and release RST/EN with the serial monitor open.
- If upload fails to synchronize, use the BOOT/RST sequence in section 5.2.

## 9. Operational notes

- Sensor sampling interval: 30 seconds.
- MQTT publishing interval: 60 seconds.
- Wi-Fi retry interval: 10 seconds.
- MQTT retry interval: 5 seconds.
- PubSubClient telemetry publication uses QoS 0; the client does not receive a broker
  acknowledgement for each publish.
- Generic readings are retained. The Domoticz JSON update is deliberately non-retained.
- The MQTT client Last Will publishes retained `offline` status if the ESP32 disconnects
  unexpectedly.
- There is no Python bridge service in the final architecture.
- Keep this guide in sync when changing broker address, topic names, device IDX, wiring,
  or credentials.
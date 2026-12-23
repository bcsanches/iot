# IoT Devices

Firmware and software for ESP32-based IoT devices.

## Devices

- [HumidityMonitor](HumidityMonitor/README.md) — room temperature and humidity monitoring using an ESP32 and an AM2302 sensor.
  See its [Deployment and Recovery guide](HumidityMonitor/DEPLOYMENT.md) to rebuild the complete setup.

Each device has its own directory with its PlatformIO project, source code, configuration example, and documentation.

## Conventions

- C++ source code, identifiers, comments, logs, and configuration keys use English.
- Device-specific code and dependencies stay inside each device directory.
- Secrets and local credentials must never be committed.
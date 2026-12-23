#pragma once

#include <Arduino.h>

namespace Config
{
	// Hardware configuration
	constexpr uint8_t DHT_PIN = 4;
	constexpr uint8_t DHT_TYPE = 22;

	// Sampling and publishing intervals
	constexpr unsigned long SENSOR_READ_INTERVAL_MS = 30'000;
	constexpr unsigned long MQTT_PUBLISH_INTERVAL_MS = 60'000;
	constexpr unsigned long WIFI_RETRY_INTERVAL_MS = 10'000;
	constexpr unsigned long MQTT_RETRY_INTERVAL_MS = 5'000;

	// MQTT configuration
	constexpr char MQTT_CLIENT_ID[] = "humidity-monitor";
	constexpr char MQTT_TOPIC_TEMPERATURE[] = "home/model-railroad/room/temperature";
	constexpr char MQTT_TOPIC_HUMIDITY[] = "home/model-railroad/room/humidity";
	constexpr char MQTT_TOPIC_STATUS[] = "home/model-railroad/room/status";
	constexpr char MQTT_TOPIC_DOMOTICZ_IN[] = "domoticz/in";
	constexpr uint16_t MQTT_PORT = 1883;

	// Domoticz configuration
	constexpr uint32_t DOMOTICZ_DEVICE_IDX = 1;
	constexpr float DOMOTICZ_HUMIDITY_DRY_LIMIT = 40.0f;
	constexpr float DOMOTICZ_HUMIDITY_COMFORTABLE_LIMIT = 60.0f;
	constexpr float DOMOTICZ_HUMIDITY_WET_LIMIT = 70.0f;
}
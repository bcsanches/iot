#include <Arduino.h>

#include "Config.h"
#include "NetworkManager.h"
#include "Secrets.h"
#include "SensorManager.h"

namespace
{
	SensorManager sensorManager(Config::DHT_PIN, Config::DHT_TYPE);

	NetworkManager networkManager(
		Secrets::MQTT_HOST,
		Config::MQTT_PORT,
		Secrets::MQTT_USERNAME,
		Secrets::MQTT_PASSWORD,
		Config::MQTT_CLIENT_ID
	);

	SensorReading latestReading;
	unsigned long lastSensorReadMs = 0;
	unsigned long lastMqttPublishMs = 0;

	void ReadSensor()
	{
		latestReading = sensorManager.Read();
		if (!latestReading.isValid)
		{
			Serial.println("Sensor reading failed.");
			return;
		}

		Serial.printf(
			"Temperature: %.1f C | Humidity: %.1f %%\n",
			latestReading.temperatureCelsius,
			latestReading.humidityPercent
		);
	}

	uint8_t GetHumidityStatus(float humidityPercent)
	{
		if (humidityPercent < Config::DOMOTICZ_HUMIDITY_DRY_LIMIT)
		{
			return 2; // Dry
		}

		if (humidityPercent <= Config::DOMOTICZ_HUMIDITY_COMFORTABLE_LIMIT)
		{
			return 1; // Comfortable
		}

		if (humidityPercent > Config::DOMOTICZ_HUMIDITY_WET_LIMIT)
		{
			return 3; // Wet
		}

		return 0; // Normal
	}

	void PublishReading()
	{
		if (!latestReading.isValid || !networkManager.IsConnected())
		{
			return;
		}

		char temperaturePayload[16];
		char humidityPayload[16];

		snprintf(
			temperaturePayload,
			sizeof(temperaturePayload),
			"%.1f",
			latestReading.temperatureCelsius
		);

		snprintf(
			humidityPayload,
			sizeof(humidityPayload),
			"%.1f",
			latestReading.humidityPercent
		);

		const bool temperaturePublished = networkManager.Publish(
			Config::MQTT_TOPIC_TEMPERATURE,
			temperaturePayload
		);
		const bool humidityPublished = networkManager.Publish(
			Config::MQTT_TOPIC_HUMIDITY,
			humidityPayload
		);

		if (temperaturePublished && humidityPublished)
		{
			Serial.println("Sensor data published to MQTT.");
		}
		else
		{
			Serial.println("Failed to publish sensor data to MQTT.");
		}

		const uint8_t humidityStatus = GetHumidityStatus(
			latestReading.humidityPercent
		);
		char domoticzPayload[128];

		snprintf(
			domoticzPayload,
			sizeof(domoticzPayload),
			"{\"command\":\"udevice\",\"idx\":%lu,\"nvalue\":0,\"svalue\":\"%.1f;%.0f;%u\"}",
			static_cast<unsigned long>(Config::DOMOTICZ_DEVICE_IDX),
			latestReading.temperatureCelsius,
			latestReading.humidityPercent,
			static_cast<unsigned int>(humidityStatus)
		);

		const bool domoticzPublished = networkManager.Publish(
			Config::MQTT_TOPIC_DOMOTICZ_IN,
			domoticzPayload,
			false
		);

		if (domoticzPublished)
		{
			Serial.println("Sensor data published to Domoticz.");
		}
		else
		{
			Serial.println("Failed to publish sensor data to Domoticz.");
		}
	}
}

void setup()
{
	Serial.begin(115200);
	delay(1500);

	Serial.println();
	Serial.println("HumidityMonitor starting...");

	sensorManager.Begin();
	networkManager.Begin();

	// Allow the sensor to stabilize before the first reading.
	delay(2000);
	ReadSensor();
	lastSensorReadMs = millis();
}

void loop()
{
	networkManager.Loop();

	const unsigned long now = millis();
	if (now - lastSensorReadMs >= Config::SENSOR_READ_INTERVAL_MS)
	{
		lastSensorReadMs = now;
		ReadSensor();
	}

	if (now - lastMqttPublishMs >= Config::MQTT_PUBLISH_INTERVAL_MS)
	{
		lastMqttPublishMs = now;
		PublishReading();
	}

	delay(10);
}
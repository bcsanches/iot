#pragma once

#include <Arduino.h>
#include <DHT.h>
#include <math.h>

struct SensorReading
{
	float temperatureCelsius = NAN;
	float humidityPercent = NAN;
	bool isValid = false;
};

class SensorManager
{
	public:
		SensorManager(uint8_t pin, uint8_t sensorType);
		void Begin();
		SensorReading Read();

	private:
		DHT m_clDht;
};
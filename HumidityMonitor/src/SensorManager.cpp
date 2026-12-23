#include "SensorManager.h"

SensorManager::SensorManager(uint8_t pin, uint8_t sensorType)
	: m_clDht(pin, sensorType)
{
}

void SensorManager::Begin()
{
	m_clDht.begin();
}

SensorReading SensorManager::Read()
{
	SensorReading reading;
	reading.temperatureCelsius = m_clDht.readTemperature();
	reading.humidityPercent = m_clDht.readHumidity();
	reading.isValid = !isnan(reading.temperatureCelsius)
			&& !isnan(reading.humidityPercent);
	return reading;
}
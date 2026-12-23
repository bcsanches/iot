#include "SensorManager.h"

SensorManager::SensorManager(uint8_t pin, uint8_t sensorType)
	: m_oDht(pin, sensorType)
{
}

void SensorManager::Begin()
{
	m_oDht.begin();
}

SensorReading SensorManager::Read()
{
	SensorReading reading;
	reading.temperatureCelsius = m_oDht.readTemperature();
	reading.humidityPercent = m_oDht.readHumidity();
	reading.isValid = !isnan(reading.temperatureCelsius)
			&& !isnan(reading.humidityPercent);
	return reading;
}
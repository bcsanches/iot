#include "SensorManager.h"

SensorManager::SensorManager(uint8_t pin, uint8_t sensorType)
    : dht_(pin, sensorType)
{
}

void SensorManager::begin()
{
    dht_.begin();
}

SensorReading SensorManager::read()
{
    SensorReading reading;
    reading.temperatureCelsius = dht_.readTemperature();
    reading.humidityPercent = dht_.readHumidity();
    reading.isValid = !isnan(reading.temperatureCelsius)
                   && !isnan(reading.humidityPercent);
    return reading;
}
#pragma once

#include <Arduino.h>
#include <math.h>
#include <DHT.h>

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
    void begin();
    SensorReading read();

private:
    DHT dht_;
};
#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

class NetworkManager
{
    public:
        NetworkManager(
            const char* mqttHost,
            uint16_t mqttPort,
            const char* mqttUsername,
            const char* mqttPassword,
            const char* clientId
        );

        void begin();
        void loop();
        bool isConnected();
        bool publish(const char* topic, const char* payload, bool retained = true);

    private:
        void connectWiFi();
        void connectMqtt();

        const char* mqttHost_;
        uint16_t mqttPort_;
        const char* mqttUsername_;
        const char* mqttPassword_;
        const char* clientId_;

        WiFiClient wifiClient_;
        PubSubClient mqttClient_;
        unsigned long lastWiFiAttemptMs_ = 0;
        unsigned long lastMqttAttemptMs_ = 0;
};
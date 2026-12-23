#include "NetworkManager.h"

#include "Config.h"
#include "Secrets.h"

NetworkManager::NetworkManager(const char* mqttHost,
                               uint16_t mqttPort,
                               const char* mqttUsername,
                               const char* mqttPassword,
                               const char* clientId)
    : mqttHost_(mqttHost),
      mqttPort_(mqttPort),
      mqttUsername_(mqttUsername),
      mqttPassword_(mqttPassword),
      clientId_(clientId),
      mqttClient_(wifiClient_)
{
}

void NetworkManager::begin()
{
    WiFi.mode(WIFI_STA);
    mqttClient_.setServer(mqttHost_, mqttPort_);
    connectWiFi();
}

void NetworkManager::loop()
{
    const unsigned long now = millis();

    if (WiFi.status() != WL_CONNECTED)
    {
        if (now - lastWiFiAttemptMs_ >= Config::WIFI_RETRY_INTERVAL_MS)
        {
            connectWiFi();
        }
        return;
    }

    if (!mqttClient_.connected())
    {
        if (now - lastMqttAttemptMs_ >= Config::MQTT_RETRY_INTERVAL_MS)
        {
            connectMqtt();
        }
        return;
    }

    mqttClient_.loop();
}

bool NetworkManager::isConnected() const
{
    return WiFi.status() == WL_CONNECTED && mqttClient_.connected();
}

bool NetworkManager::publish(const char* topic, const char* payload, bool retained)
{
    return mqttClient_.connected() && mqttClient_.publish(topic, payload, retained);
}

void NetworkManager::connectWiFi()
{
    lastWiFiAttemptMs_ = millis();
    Serial.printf("Connecting to Wi-Fi network: %s\n", Secrets::WIFI_SSID);
    WiFi.begin(Secrets::WIFI_SSID, Secrets::WIFI_PASSWORD);
}

void NetworkManager::connectMqtt()
{
    lastMqttAttemptMs_ = millis();
    Serial.printf("Connecting to MQTT broker %s:%u...\n", mqttHost_, mqttPort_);

    bool connected = false;
    if (mqttUsername_ != nullptr && mqttUsername_[0] != '\0')
    {
        connected = mqttClient_.connect(clientId_, mqttUsername_, mqttPassword_,
                                         Config::MQTT_TOPIC_STATUS, 1, true, "offline");
    }
    else
    {
        connected = mqttClient_.connect(clientId_,
                                         Config::MQTT_TOPIC_STATUS, 1, true, "offline");
    }

    if (connected)
    {
        Serial.println("MQTT connection established.");
        mqttClient_.publish(Config::MQTT_TOPIC_STATUS, "online", true);
    }
    else
    {
        Serial.printf("MQTT connection failed. State: %d\n", mqttClient_.state());
    }
}
#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

class NetworkManager
{
	public:
		NetworkManager(
			const char *mqttHost,
			uint16_t mqttPort,
			const char *mqttUsername,
			const char *mqttPassword,
			const char *clientId
		);

		void Begin();
		void Loop();
		bool IsConnected();
		bool Publish(const char *topic, const char *payload, bool retained = true);

	private:
		void ConnectWiFi();
		void ConnectMqtt();

		const char *m_pszMqttHost;
		uint16_t m_nMqttPort;
		const char *m_pszMqttUsername;
		const char *m_pszMqttPassword;
		const char *m_pszClientId;

		WiFiClient m_clWifiClient;
		PubSubClient m_clMqttClient;
		unsigned long m_ulLastWiFiAttemptMs = 0;
		unsigned long m_ulLastMqttAttemptMs = 0;
};
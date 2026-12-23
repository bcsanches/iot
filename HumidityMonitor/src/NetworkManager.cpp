#include "NetworkManager.h"

#include "Config.h"
#include "Secrets.h"

NetworkManager::NetworkManager(
	const char *mqttHost,
	uint16_t mqttPort,
	const char *mqttUsername,
	const char *mqttPassword,
	const char *clientId
)
	: m_pszMqttHost(mqttHost)
	, m_nMqttPort(mqttPort)
	, m_pszMqttUsername(mqttUsername)
	, m_pszMqttPassword(mqttPassword)
	, m_pszClientId(clientId)
	, m_clMqttClient(m_clWifiClient)
{
}

void NetworkManager::Begin()
{
	WiFi.mode(WIFI_STA);
	m_clMqttClient.setServer(m_pszMqttHost, m_nMqttPort);
	ConnectWiFi();
}

void NetworkManager::Loop()
{
	const unsigned long now = millis();

	if (WiFi.status() != WL_CONNECTED)
	{
		if (now - m_ulLastWiFiAttemptMs >= Config::WIFI_RETRY_INTERVAL_MS)
		{
			ConnectWiFi();
		}
		return;
	}

	if (!m_clMqttClient.connected())
	{
		if (now - m_ulLastMqttAttemptMs >= Config::MQTT_RETRY_INTERVAL_MS)
		{
			ConnectMqtt();
		}
		return;
	}

	m_clMqttClient.loop();
}

bool NetworkManager::IsConnected()
{
	return WiFi.status() == WL_CONNECTED && m_clMqttClient.connected();
}

bool NetworkManager::Publish(const char *topic, const char *payload, bool retained)
{
	return m_clMqttClient.connected() && m_clMqttClient.publish(topic, payload, retained);
}

void NetworkManager::ConnectWiFi()
{
	m_ulLastWiFiAttemptMs = millis();
	Serial.printf("Connecting to Wi-Fi network: %s\n", Secrets::WIFI_SSID);
	WiFi.begin(Secrets::WIFI_SSID, Secrets::WIFI_PASSWORD);
}

void NetworkManager::ConnectMqtt()
{
	m_ulLastMqttAttemptMs = millis();
	Serial.printf(
		"Connecting to MQTT broker %s:%u...\n",
		m_pszMqttHost,
		m_nMqttPort
	);

	bool connected = false;
	if (m_pszMqttUsername != nullptr && m_pszMqttUsername[0] != '\0')
	{
		connected = m_clMqttClient.connect(
			m_pszClientId,
			m_pszMqttUsername,
			m_pszMqttPassword,
			Config::MQTT_TOPIC_STATUS,
			1,
			true,
			"offline"
		);
	}
	else
	{
		connected = m_clMqttClient.connect(
			m_pszClientId,
			Config::MQTT_TOPIC_STATUS,
			1,
			true,
			"offline"
		);
	}

	if (connected)
	{
		Serial.println("MQTT connection established.");
		m_clMqttClient.publish(Config::MQTT_TOPIC_STATUS, "online", true);
	}
	else
	{
		Serial.printf(
			"MQTT connection failed. State: %d\n",
			m_clMqttClient.state()
		);
	}
}
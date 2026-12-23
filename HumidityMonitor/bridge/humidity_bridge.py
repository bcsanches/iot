#!/usr/bin/env python3

import json
import logging
import math
import os
import sys

import paho.mqtt.client as mqtt

MQTT_HOST = os.getenv("MQTT_HOST", "127.0.0.1")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_USERNAME = os.environ["MQTT_USERNAME"]
MQTT_PASSWORD = os.environ["MQTT_PASSWORD"]
MQTT_CLIENT_ID = os.getenv("MQTT_CLIENT_ID", "humidity-bridge")

TEMPERATURE_TOPIC = "home/model-railroad/room/temperature"
HUMIDITY_TOPIC = "home/model-railroad/room/humidity"
DOMOTICZ_TOPIC = "domoticz/in"
DOMOTICZ_IDX = int(os.getenv("DOMOTICZ_IDX", "1"))

DRY_HUMIDITY_LIMIT = float(os.getenv("DRY_HUMIDITY_LIMIT", "40"))
COMFORTABLE_HUMIDITY_LIMIT = float(os.getenv("COMFORTABLE_HUMIDITY_LIMIT", "60"))
WET_HUMIDITY_LIMIT = float(os.getenv("WET_HUMIDITY_LIMIT", "70"))

sensorReading = {
	"temperature": None,
	"humidity": None
}


def GetHumidityStatus(humidity):
	if humidity < DRY_HUMIDITY_LIMIT:
		return 2
	if humidity <= COMFORTABLE_HUMIDITY_LIMIT:
		return 1
	if humidity > WET_HUMIDITY_LIMIT:
		return 3
	return 0


def PublishToDomoticz(client):
	temperature = sensorReading["temperature"]
	humidity = sensorReading["humidity"]

	if temperature is None or humidity is None:
		return

	humidityStatus = GetHumidityStatus(humidity)
	payload = {
		"idx": DOMOTICZ_IDX,
		"nvalue": 0,
		"svalue": f"{temperature:.1f};{round(humidity)};{humidityStatus}"
	}

	result = client.publish(
		DOMOTICZ_TOPIC,
		json.dumps(payload, separators=(",", ":")),
		qos=1,
		retain=False
	)

	if result.rc != mqtt.MQTT_ERR_SUCCESS:
		logging.error("Failed to publish data to Domoticz: %s", result.rc)
	else:
		logging.info(
			"Published to Domoticz: %.1f C, %.0f%% RH, status %d",
			temperature,
			humidity,
			humidityStatus
		)


def OnConnect(client, userdata, flags, reasonCode, properties):
	if reasonCode != 0:
		logging.error("MQTT connection rejected: %s", reasonCode)
		return

	logging.info("Connected to MQTT broker at %s:%d", MQTT_HOST, MQTT_PORT)
	client.subscribe([(TEMPERATURE_TOPIC, 1), (HUMIDITY_TOPIC, 1)])
	logging.info("Subscribed to sensor topics")


def OnMessage(client, userdata, message):
	try:
		value = float(message.payload.decode("utf-8").strip())
	except (UnicodeDecodeError, ValueError):
		logging.warning("Ignoring invalid payload on topic %s", message.topic)
		return

	if not math.isfinite(value):
		logging.warning("Ignoring non-finite value on topic %s", message.topic)
		return

	if message.topic == TEMPERATURE_TOPIC:
		if value < -40 or value > 80:
			logging.warning("Ignoring out-of-range temperature: %s", value)
			return
		sensorReading["temperature"] = value
	elif message.topic == HUMIDITY_TOPIC:
		if value < 0 or value > 100:
			logging.warning("Ignoring out-of-range humidity: %s", value)
			return
		sensorReading["humidity"] = value
	else:
		return

	PublishToDomoticz(client)


def Main():
	logging.basicConfig(
		level=logging.INFO,
		format="%(asctime)s %(levelname)s: %(message)s"
	)

	client = mqtt.Client(
		callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
		client_id=MQTT_CLIENT_ID,
		protocol=mqtt.MQTTv311
	)
	client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)
	client.on_connect = OnConnect
	client.on_message = OnMessage
	client.reconnect_delay_set(min_delay=1, max_delay=30)

	logging.info("Starting HumidityMonitor bridge")
	client.connect(MQTT_HOST, MQTT_PORT, keepalive=60)
	client.loop_forever()


if __name__ == "__main__":
	try:
		Main()
	except KeyboardInterrupt:
		logging.info("HumidityMonitor bridge stopped")
		sys.exit(0)
	except Exception:
		logging.exception("HumidityMonitor bridge terminated unexpectedly")
		sys.exit(1)
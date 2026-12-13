#pragma once

// Copy to secrets.h and fill in your values. secrets.h is gitignored.
constexpr const char *WIFI_SSID = "YOUR_WIFI_NAME";
constexpr const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

constexpr const char *MQTT_BROKER = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;
constexpr const char *MQTT_CLIENT_ID = "esp32-smart-agriculture-cool";
constexpr const char *MQTT_USERNAME = "";
constexpr const char *MQTT_PASSWORD = "";

// Password required by ArduinoOTA. Change this before deployment.
constexpr const char *OTA_PASSWORD = "change-this-ota-password";

#pragma once

// 1 = demo readings without sensors. 0 = real hardware.
#define SIMULATION_MODE 0
// 1 = WiFi + MQTT + dashboard + OTA. 0 = local OLED/relay test.
#define ENABLE_WIFI 1
// Deep sleep is OFF by default so OTA/dashboard stay reachable during testing.
// Set to 1 for battery deployment; wake by timer or GPIO33 button.
#define ENABLE_DEEP_SLEEP 0

// Pins
constexpr uint8_t SOIL_MOISTURE_PIN = 34;  // ADC1, input only
constexpr uint8_t LDR_PIN = 35;            // ADC1, input only
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t RELAY_PIN = 26;
constexpr uint8_t STATUS_LED_PIN = 2;
constexpr uint8_t WAKE_BUTTON_PIN = 33;    // RTC GPIO, button to GND
constexpr uint8_t OLED_I2C_ADDRESS = 0x3C;
constexpr bool RELAY_ACTIVE_LOW = true;  // most relay modules trigger on LOW

// Soil calibration: measure your sensor in dry air/soil and in water,
// then replace these raw ADC values.
constexpr int SOIL_ADC_DRY = 3200;
constexpr int SOIL_ADC_WET = 1400;

// Irrigation safety and thresholds
constexpr float SOIL_START_IRRIGATION_PERCENT = 35.0f;
constexpr float SOIL_STOP_IRRIGATION_PERCENT = 60.0f;
constexpr unsigned long MAX_PUMP_RUN_MS = 30000;       // never run >30 s
constexpr unsigned long MIN_PUMP_REST_MS = 60000;      // rest 60 s after run
constexpr unsigned long SAMPLE_INTERVAL_MS = 5000;
constexpr unsigned long DEEP_SLEEP_SECONDS = 300;      // 5 minutes

constexpr const char *MQTT_TOPIC_TELEMETRY = "smart-agriculture/telemetry";
constexpr const char *MQTT_TOPIC_STATUS = "smart-agriculture/status";
constexpr const char *MQTT_TOPIC_COMMAND = "smart-agriculture/command";
constexpr const char *OTA_HOSTNAME = "esp32-smart-agriculture";

/*
  Week 4 Major Project - IoT Smart Agriculture System
  ----------------------------------------------------
  ESP32 + capacitive soil-moisture sensor + DHT22 + LDR + OLED
  + relay-controlled water pump + WiFi/MQTT + web dashboard
  + FreeRTOS tasks + OTA updates + optional deep sleep.

  FreeRTOS tasks:
    SensorTask  - reads soil, temperature, humidity and light
    ControlTask - automated irrigation with safety limits
    DisplayTask - updates OLED status
    NetworkTask - WiFi, MQTT, dashboard and OTA handling

  Libraries:
    DHT sensor library by Adafruit, Adafruit SSD1306, Adafruit GFX,
    PubSubClient. WiFi/WebServer/ArduinoOTA/FreeRTOS are in ESP32 core.

  Safety:
    - Pump stops at target moisture, after MAX_PUMP_RUN_MS, or on command.
    - Relay defaults OFF at boot.
    - Use a relay/optocoupler module and separate pump power supply.
    - Never connect mains voltage unless qualified and properly enclosed.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "config.h"
#include "secrets.h"

#if ENABLE_WIFI
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#endif

#include <esp_sleep.h>

#define DHT_TYPE DHT22
DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

#if ENABLE_WIFI
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
WebServer server(80);
#endif

struct FarmState {
  unsigned long timestampMs = 0;
  float soilPercent = NAN;
  float temperatureC = NAN;
  float humidityPercent = NAN;
  float lightPercent = NAN;
  bool pumpOn = false;
  bool autoMode = true;
  String pumpReason = "boot";
};

FarmState state;
SemaphoreHandle_t stateMutex;
QueueHandle_t telemetryQueue;
bool oledReady = false;
unsigned long pumpStartedAt = 0;
unsigned long pumpStoppedAt = 0;
unsigned long bootAt = 0;

String jsonNumber(float value, uint8_t decimals) {
  if (isnan(value) || isinf(value)) return "null";
  return String(value, decimals);
}

String stateToJson(const FarmState &s) {
  String json = "{";
  json += "\"timestamp_ms\":" + String(s.timestampMs);
  json += ",\"soil_moisture_percent\":" + jsonNumber(s.soilPercent, 1);
  json += ",\"temperature_c\":" + jsonNumber(s.temperatureC, 2);
  json += ",\"humidity_percent\":" + jsonNumber(s.humidityPercent, 1);
  json += ",\"light_percent\":" + jsonNumber(s.lightPercent, 1);
  json += ",\"pump_on\":" + String(s.pumpOn ? "true" : "false");
  json += ",\"auto_mode\":" + String(s.autoMode ? "true" : "false");
  json += ",\"pump_reason\":\"" + s.pumpReason + "\"}";
  return json;
}

FarmState copyState() {
  FarmState copy;
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  copy = state;
  xSemaphoreGive(stateMutex);
  return copy;
}

void setPump(bool on, const String &reason) {
  xSemaphoreTake(stateMutex, portMAX_DELAY);
  if (state.pumpOn == on) {
    state.pumpReason = reason;
    xSemaphoreGive(stateMutex);
    return;
  }
  state.pumpOn = on;
  state.pumpReason = reason;
  xSemaphoreGive(stateMutex);

  const bool pinLevel = RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(RELAY_PIN, pinLevel ? HIGH : LOW);
  digitalWrite(STATUS_LED_PIN, on ? HIGH : LOW);
  if (on) pumpStartedAt = millis();
  else pumpStoppedAt = millis();
  Serial.printf("Pump %s (%s)\n", on ? "ON" : "OFF", reason.c_str());
}

float readSoilPercent() {
#if SIMULATION_MODE
  return constrain(42.0f + 28.0f * sin(millis() / 45000.0f), 0.0f, 100.0f);
#else
  long total = 0;
  for (int i = 0; i < 16; i++) total += analogRead(SOIL_MOISTURE_PIN);
  const float raw = total / 16.0f;
  // Capacitive sensors usually read lower when wet.
  return constrain(map(raw, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100), 0.0f, 100.0f);
#endif
}

float readLightPercent() {
#if SIMULATION_MODE
  return constrain(58.0f + 38.0f * sin(millis() / 60000.0f), 0.0f, 100.0f);
#else
  long total = 0;
  for (int i = 0; i < 16; i++) total += analogRead(LDR_PIN);
  return constrain((total / 16.0f) * 100.0f / 4095.0f, 0.0f, 100.0f);
#endif
}

void SensorTask(void *parameter) {
  (void)parameter;
  for (;;) {
    FarmState reading;
    reading.timestampMs = millis();
    reading.soilPercent = readSoilPercent();
    reading.lightPercent = readLightPercent();
#if SIMULATION_MODE
    reading.temperatureC = 30.0f + 3.0f * sin(millis() / 50000.0f);
    reading.humidityPercent = 58.0f + 10.0f * sin(millis() / 70000.0f);
#else
    reading.temperatureC = dht.readTemperature();
    reading.humidityPercent = dht.readHumidity();
#endif

    xSemaphoreTake(stateMutex, portMAX_DELAY);
    state.timestampMs = reading.timestampMs;
    state.soilPercent = reading.soilPercent;
    state.temperatureC = reading.temperatureC;
    state.humidityPercent = reading.humidityPercent;
    state.lightPercent = reading.lightPercent;
    reading.pumpOn = state.pumpOn;
    reading.autoMode = state.autoMode;
    reading.pumpReason = state.pumpReason;
    xSemaphoreGive(stateMutex);

    xQueueOverwrite(telemetryQueue, &reading);
    Serial.println(stateToJson(reading));
    vTaskDelay(pdMS_TO_TICKS(SAMPLE_INTERVAL_MS));
  }
}

void ControlTask(void *parameter) {
  (void)parameter;
  for (;;) {
    const FarmState s = copyState();
    const unsigned long now = millis();

    if (s.pumpOn && now - pumpStartedAt >= MAX_PUMP_RUN_MS) {
      setPump(false, "max_run_safety");
    } else if (s.autoMode && !isnan(s.soilPercent)) {
      if (!s.pumpOn && s.soilPercent <= SOIL_START_IRRIGATION_PERCENT &&
          now - pumpStoppedAt >= MIN_PUMP_REST_MS) {
        setPump(true, "soil_dry");
      } else if (s.pumpOn && s.soilPercent >= SOIL_STOP_IRRIGATION_PERCENT) {
        setPump(false, "soil_wet_enough");
      }
    }

#if ENABLE_DEEP_SLEEP
    // Battery mode: after 45 s awake and with pump off, sleep to save power.
    if (!copyState().pumpOn && now - bootAt > 45000) {
      Serial.println("Entering deep sleep");
      Serial.flush();
      esp_sleep_enable_timer_wakeup(DEEP_SLEEP_SECONDS * 1000000ULL);
      esp_sleep_enable_ext0_wakeup(GPIO_NUM_33, 0);  // button press to GND
      esp_deep_sleep_start();
    }
#endif
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void DisplayTask(void *parameter) {
  (void)parameter;
  for (;;) {
    if (oledReady) {
      const FarmState s = copyState();
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0);
      display.println("SMART AGRICULTURE");
      display.println("-----------------");
      display.printf("Soil: %.0f %%\n", s.soilPercent);
      display.printf("Temp: %.1f C\n", s.temperatureC);
      display.printf("Humidity: %.0f %%\n", s.humidityPercent);
      display.printf("Light: %.0f %%\n", s.lightPercent);
      display.printf("Pump: %s  Auto:%s\n", s.pumpOn ? "ON" : "OFF",
                     s.autoMode ? "YES" : "NO");
#if ENABLE_WIFI
      display.println(WiFi.status() == WL_CONNECTED
                          ? WiFi.localIP().toString() : "WiFi offline");
#endif
      display.display();
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

#if ENABLE_WIFI
void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) message += static_cast<char>(payload[i]);
  Serial.printf("MQTT %s: %s\n", topic, message.c_str());

  if (message == "pump_on") {
    xSemaphoreTake(stateMutex, portMAX_DELAY); state.autoMode = false; xSemaphoreGive(stateMutex);
    setPump(true, "mqtt_manual_on");
  } else if (message == "pump_off") {
    setPump(false, "mqtt_manual_off");
  } else if (message == "auto") {
    xSemaphoreTake(stateMutex, portMAX_DELAY); state.autoMode = true; xSemaphoreGive(stateMutex);
  } else if (message == "manual") {
    xSemaphoreTake(stateMutex, portMAX_DELAY); state.autoMode = false; xSemaphoreGive(stateMutex);
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  const unsigned long startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < 20000) {
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Dashboard: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi timed out; check secrets.h");
  }
}

void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  const bool connected = strlen(MQTT_USERNAME) > 0
      ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD,
                     MQTT_TOPIC_STATUS, 0, true, "offline")
      : mqtt.connect(MQTT_CLIENT_ID, MQTT_TOPIC_STATUS, 0, true, "offline");
  if (connected) {
    mqtt.publish(MQTT_TOPIC_STATUS, "online", true);
    mqtt.subscribe(MQTT_TOPIC_COMMAND);
    Serial.println("MQTT connected");
  } else {
    Serial.printf("MQTT failed, state=%d\n", mqtt.state());
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

const char DASHBOARD_HTML[] PROGMEM = R"HTML(
<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Agriculture</title>
<script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
<style>body{font-family:Arial;background:#052e16;color:#ecfdf5;margin:0;padding:20px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:14px}
.card,.panel{background:#14532d;border-radius:14px;padding:16px}.value{font-size:30px;font-weight:bold}
.panel{margin-top:16px}button{padding:10px 14px;border:0;border-radius:8px;margin:4px;cursor:pointer}</style>
</head><body><h1>🌱 Smart Agriculture</h1>
<div class="cards">
<div class="card">Soil<div class="value" id="soil">--%</div></div>
<div class="card">Temperature<div class="value" id="temp">--°C</div></div>
<div class="card">Humidity<div class="value" id="hum">--%</div></div>
<div class="card">Light<div class="value" id="light">--%</div></div>
<div class="card">Pump<div class="value" id="pump">--</div></div>
</div>
<p><button onclick="cmd('pump_on')">Pump ON</button>
<button onclick="cmd('pump_off')">Pump OFF</button>
<button onclick="cmd('auto')">Auto mode</button></p>
<div class="panel"><canvas id="chart"></canvas></div>
<script>
let labels=[],soil=[],temp=[],light=[];
const chart=new Chart(document.getElementById('chart'),{type:'line',data:{labels,datasets:[
{label:'Soil %',data:soil,borderColor:'#4ade80',tension:.3},
{label:'Temp °C',data:temp,borderColor:'#fb923c',tension:.3},
{label:'Light %',data:light,borderColor:'#facc15',tension:.3}]}});
async function cmd(c){await fetch('/api/command?cmd='+c,{method:'POST'});refresh();}
async function refresh(){const r=await (await fetch('/api/latest')).json();
soilEl.textContent=r.soil_moisture_percent+'%';tempEl.textContent=r.temperature_c+'°C';
hum.textContent=r.humidity_percent+'%';lightEl.textContent=r.light_percent+'%';
pump.textContent=r.pump_on?'ON':'OFF';
labels.push(Math.round(r.timestamp_ms/1000)+'s');soil.push(r.soil_moisture_percent);
temp.push(r.temperature_c);light.push(r.light_percent);
if(labels.length>60){labels.shift();soil.shift();temp.shift();light.shift();}
chart.update();}
const soilEl=document.getElementById('soil'),tempEl=document.getElementById('temp'),
lightEl=document.getElementById('light');
refresh();setInterval(refresh,5000);
</script></body></html>
)HTML";

void startDashboardAndOta() {
  server.on("/", []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
  server.on("/api/latest", []() {
    server.send(200, "application/json", stateToJson(copyState()));
  });
  server.on("/api/command", HTTP_POST, []() {
    const String cmd = server.arg("cmd");
    if (cmd == "pump_on") {
      xSemaphoreTake(stateMutex, portMAX_DELAY); state.autoMode = false; xSemaphoreGive(stateMutex);
      setPump(true, "dashboard_manual_on");
    } else if (cmd == "pump_off") setPump(false, "dashboard_manual_off");
    else if (cmd == "auto") {
      xSemaphoreTake(stateMutex, portMAX_DELAY); state.autoMode = true; xSemaphoreGive(stateMutex);
    }
    server.send(200, "application/json", stateToJson(copyState()));
  });
  server.begin();

  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() { setPump(false, "ota_update"); Serial.println("OTA start"); });
  ArduinoOTA.onEnd([]() { Serial.println("OTA complete"); });
  ArduinoOTA.onError([](ota_error_t error) { Serial.printf("OTA error %u\n", error); });
  ArduinoOTA.begin();
  Serial.println("Dashboard and OTA ready");
}

void NetworkTask(void *parameter) {
  (void)parameter;
  connectWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  mqtt.setBufferSize(512);
  startDashboardAndOta();

  FarmState telemetry;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) connectWiFi();
    ensureMqtt();
    mqtt.loop();
    server.handleClient();
    ArduinoOTA.handle();

    if (xQueueReceive(telemetryQueue, &telemetry, 0) == pdTRUE &&
        mqtt.connected()) {
      mqtt.publish(MQTT_TOPIC_TELEMETRY, stateToJson(telemetry).c_str(), true);
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
#endif

void setup() {
  bootAt = millis();
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(WAKE_BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);  // pump OFF
  digitalWrite(STATUS_LED_PIN, LOW);
  analogReadResolution(12);
  Wire.begin(21, 22);
  dht.begin();
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS);
  if (!oledReady) Serial.println("OLED not found at 0x3C");

  stateMutex = xSemaphoreCreateMutex();
  telemetryQueue = xQueueCreate(1, sizeof(FarmState));

  xTaskCreatePinnedToCore(SensorTask, "SensorTask", 4096, nullptr, 2, nullptr, 1);
  xTaskCreatePinnedToCore(ControlTask, "ControlTask", 4096, nullptr, 3, nullptr, 1);
  xTaskCreatePinnedToCore(DisplayTask, "DisplayTask", 4096, nullptr, 1, nullptr, 1);
#if ENABLE_WIFI
  xTaskCreatePinnedToCore(NetworkTask, "NetworkTask", 8192, nullptr, 2, nullptr, 0);
#endif
  Serial.println("Smart Agriculture system started");
}

void loop() {
  // All work runs in FreeRTOS tasks.
  vTaskDelay(pdMS_TO_TICKS(1000));
}

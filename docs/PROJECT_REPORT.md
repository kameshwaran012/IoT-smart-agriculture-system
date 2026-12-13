# Major Project Report: IoT Smart Agriculture System

## Abstract

This project presents an ESP32-based IoT smart agriculture system for
monitoring soil and environmental conditions and automating irrigation. The
system measures soil moisture, air temperature, humidity and light intensity.
It displays live status on an OLED, publishes telemetry to an MQTT broker,
provides a web dashboard with graphs and manual controls, and switches a
water pump through a relay when the soil becomes dry. FreeRTOS separates
sensing, control, display and networking into concurrent tasks. OTA firmware
updates and optional deep sleep support product maintenance and battery
operation.

## Problem statement

Manual irrigation can waste water and may not respond quickly when soil dries.
Small farms, gardens and plant nurseries need a low-cost system that monitors
conditions continuously, waters only when required, prevents pump over-run,
and allows remote observation and control.

## Objectives

1. Measure soil moisture, temperature, humidity and light.
2. Automate irrigation using soil-moisture thresholds.
3. Protect the pump and plants with maximum-run and rest timers.
4. Display local status without needing a phone.
5. Publish cloud telemetry using MQTT.
6. Provide a live web dashboard and manual override.
7. Use FreeRTOS multitasking.
8. Support OTA updates and low-power deep sleep.
9. Document PCB and enclosure plans for product development.

## System design

The capacitive soil sensor and LDR connect to ESP32 ADC1 pins GPIO34 and
GPIO35. The DHT22 connects to GPIO4. The SSD1306 OLED uses I2C on GPIO21 and
GPIO22. A relay module on GPIO26 switches the pump. GPIO33 is reserved for a
wake button.

SensorTask samples every five seconds and updates a mutex-protected shared
state. ControlTask checks irrigation rules every 500 ms. DisplayTask refreshes
the OLED every second. NetworkTask runs on core 0 and handles WiFi, MQTT,
HTTP dashboard requests and ArduinoOTA.

## Irrigation algorithm

Hysteresis prevents rapid relay switching. Irrigation starts at or below
35% soil moisture and stops at or above 60%. A 30-second maximum run timer
and 60-second rest timer protect against sensor faults, empty tanks and pump
overheating. Manual commands disable auto mode until the user sends `auto`.

## Cloud and dashboard

Telemetry is published as JSON to `smart-agriculture/telemetry`. Commands are
received on `smart-agriculture/command`. The ESP32 web server provides
`/api/latest`, a dashboard with live cards and Chart.js graphs, and pump
control buttons.

## Power management and OTA

For battery deployment, deep sleep can be enabled in `config.h`. The ESP32
sleeps after an awake period if the pump is off and wakes by timer or button.
OTA updates use ArduinoOTA with a hostname and password; the pump is forced
off when an update starts.

## PCB and enclosure

The PCB plan uses a two-layer board with separated logic and pump-power
areas, screw terminals for external devices, test points, mounting holes and
clear silkscreen labels. The enclosure plan uses a weather-resistant box or
PETG 3D-printed housing with cable glands, OLED window, ventilation protected
from direct water, and separated wet/dry compartments.

## Expected results

The OLED and dashboard show live readings. When soil dries below the start
threshold, the relay and pump turn on. Irrigation stops at the target moisture
or safety timeout. MQTT subscribers receive JSON telemetry every sample
period, and manual commands control the pump remotely.

## Limitations

- Soil percentage depends on sensor calibration and soil type.
- Public MQTT brokers are not private or secure.
- Deep sleep reduces dashboard/OTA availability while asleep.
- Water-level sensing is not included; a float switch is a future addition.
- Outdoor deployment needs proper waterproofing and lightning/surge care.

## Future scope

Add water-tank level sensing, flow measurement, rain prediction, multiple
soil zones, solar charging, LoRa for long-range fields, cloud database
history, mobile notifications and machine-learning irrigation scheduling.

## Conclusion

The project integrates sensing, embedded control, FreeRTOS, IoT networking,
cloud messaging, web visualisation, OTA maintenance, low-power design, PCB
planning and enclosure design into a complete smart-agriculture product
prototype.

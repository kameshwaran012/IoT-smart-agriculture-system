# Testing Checklist

## Safety first

- [ ] Pump tested last, after relay logic is verified with LED/multimeter.
- [ ] Relay is OFF immediately after ESP32 reset.
- [ ] Pump uses separate suitable power supply.
- [ ] Water cannot reach ESP32, relay or power supply.
- [ ] No mains voltage is used in the student prototype.

## Sensors

- [ ] Soil percentage rises when probe is placed in wet soil/water.
- [ ] Soil percentage falls in dry soil/air.
- [ ] Dry/wet calibration values updated in `config.h`.
- [ ] DHT22 temperature and humidity are realistic.
- [ ] Covering LDR lowers light percentage.

## Irrigation

- [ ] Pump starts at or below 35% soil in auto mode.
- [ ] Pump stops at or above 60% soil.
- [ ] Pump stops after 30 seconds even if soil remains dry.
- [ ] Pump does not restart during 60-second rest period.
- [ ] Dashboard and MQTT manual ON/OFF work.
- [ ] `auto` command restores automatic control.

## OLED, WiFi, MQTT, dashboard

- [ ] OLED shows soil, temperature, humidity, light, pump and IP.
- [ ] Dashboard opens at ESP32 IP address.
- [ ] Graphs update every five seconds.
- [ ] MQTT telemetry JSON arrives on `smart-agriculture/telemetry`.
- [ ] MQTT commands work on `smart-agriculture/command`.
- [ ] Status topic shows retained online/offline state.

## FreeRTOS, OTA and deep sleep

- [ ] Serial logs continue while dashboard is open.
- [ ] OLED updates while MQTT is reconnecting.
- [ ] ESP32 appears as a network port in Arduino IDE.
- [ ] OTA upload asks for password and completes.
- [ ] Pump turns off during OTA.
- [ ] With deep sleep enabled, ESP32 wakes by timer.
- [ ] GPIO33 button wakes ESP32 from deep sleep.

## Simulation

```bash
python3 simulation/simulate_farm.py --samples 24
python3 -m unittest discover -s tests -v
```

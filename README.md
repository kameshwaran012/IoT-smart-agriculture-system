# Week 4 Major Project — IoT Smart Agriculture System

A complete ESP32-based smart agriculture system that monitors soil moisture,
temperature, humidity and light; automatically controls irrigation through a
relay and water pump; displays status on an OLED; reports data to the cloud
through MQTT; and supports FreeRTOS multitasking, OTA firmware updates and
optional deep sleep for battery optimisation.

## Requirement coverage

| Requirement | Implementation |
|---|---|
| Soil moisture monitoring | Capacitive soil sensor on GPIO34 with calibration |
| Temperature monitoring | DHT22 on GPIO4, also reports humidity |
| Light monitoring | LDR divider on GPIO35 |
| Automated irrigation | Relay on GPIO26, hysteresis thresholds and safety timers |
| OLED status display | SSD1306 I2C OLED, FreeRTOS display task |
| WiFi + MQTT cloud reporting | JSON telemetry, status and command topics |
| FreeRTOS multitasking | Sensor, control, display and network tasks |
| Deep sleep | Optional timer + GPIO33 button wake-up |
| OTA updates | ArduinoOTA with hostname and password |
| Web dashboard | ESP32-hosted live cards, graphs and pump controls |
| PCB design | Schematic/netlist, layout rules and BOM in `hardware/pcb/` |
| 3D enclosure plan | Dimensions, parts and print settings in `hardware/enclosure/` |
| Full documentation | Report, wiring, flowchart and testing docs |

## System architecture

```text
Soil sensor ─┐
DHT22 ───────┼─> SensorTask ─> shared state ─> ControlTask ─> Relay ─> Pump
LDR ─────────┘                     │   │
                                   │   ├─> DisplayTask ─> OLED
                                   │   └─> NetworkTask ─> MQTT broker
                                   └─────> Web dashboard + OTA
```

## Hardware

| Component | Suggested part |
|---|---|
| Controller | ESP32 DevKit |
| Soil sensor | Capacitive soil-moisture sensor v1.2 |
| Temperature/humidity | DHT22 |
| Light | LDR + 10 kΩ resistor |
| Display | 0.96" SSD1306 OLED I2C |
| Pump switching | 5 V optocoupler relay module |
| Pump | 5–12 V DC mini water pump |
| Power | Separate pump supply; regulated 5 V/3.3 V logic supply |
| Optional battery | 18650 cell + TP4056 charger + boost/buck converter |

Full bill of materials: [`docs/BOM.md`](docs/BOM.md)  
Wiring: [`docs/WIRING.md`](docs/WIRING.md)

## Pin map

| Function | ESP32 pin |
|---|---|
| Soil moisture ADC | GPIO34 |
| LDR ADC | GPIO35 |
| DHT22 data | GPIO4 |
| Relay input | GPIO26 |
| Status LED | GPIO2 |
| Wake button | GPIO33 |
| OLED SDA / SCL | GPIO21 / GPIO22 |

## Setup

1. Install Arduino IDE and the ESP32 board package.
2. Install libraries:
   - DHT sensor library by Adafruit
   - Adafruit SSD1306
   - Adafruit GFX Library
   - PubSubClient by Nick O'Leary
3. Copy `src/SmartAgriculture/secrets.example.h` to
   `src/SmartAgriculture/secrets.h`.
4. Enter WiFi, MQTT and OTA password values in `secrets.h`.
5. Calibrate `SOIL_ADC_DRY` and `SOIL_ADC_WET` in `config.h`.
6. Open `src/SmartAgriculture/SmartAgriculture.ino`.
7. Select **ESP32 Dev Module** and the correct port.
8. Upload and open Serial Monitor at **115200 baud**.
9. Open the printed dashboard IP address in a browser.

## Irrigation logic

- Pump starts when soil moisture is at or below **35%**.
- Pump stops when soil moisture reaches **60%**.
- Pump never runs longer than **30 seconds** continuously.
- Pump rests for at least **60 seconds** after a run.
- Manual MQTT/dashboard commands switch to manual mode.
- `auto` command returns to automatic irrigation.
- Relay is forced OFF during boot and OTA update.

## MQTT topics

| Topic | Purpose |
|---|---|
| `smart-agriculture/telemetry` | JSON sensor and pump data |
| `smart-agriculture/status` | Retained online/offline status |
| `smart-agriculture/command` | `pump_on`, `pump_off`, `auto`, `manual` |

Example telemetry:

```json
{
  "timestamp_ms": 60000,
  "soil_moisture_percent": 32.5,
  "temperature_c": 30.4,
  "humidity_percent": 57.0,
  "light_percent": 72.0,
  "pump_on": true,
  "auto_mode": true,
  "pump_reason": "soil_dry"
}
```

## OTA update

After the first USB upload, the ESP32 appears in Arduino IDE under
**Tools → Port → Network Ports** as `esp32-smart-agriculture`. Select it and
upload normally; enter the OTA password from `secrets.h` when asked. Keep the
pump disconnected or supervised during firmware updates.

## Deep sleep

Deep sleep is disabled by default for testing, dashboard access and OTA.
For battery deployment set `ENABLE_DEEP_SLEEP` to `1` in `config.h`. The
ESP32 then sleeps after 45 seconds awake if the pump is off, wakes after
5 minutes, or wakes immediately when the GPIO33 button is pressed.

## Demo without hardware

- Open `dashboard/index.html` for simulated live graphs.
- Set `SIMULATION_MODE` to `1` in firmware for OLED/MQTT/dashboard demo.
- Run:

```bash
python3 simulation/simulate_farm.py --samples 24
python3 -m unittest discover -s tests -v
```

## Documentation

- [`docs/PROJECT_REPORT.md`](docs/PROJECT_REPORT.md)
- [`docs/WIRING.md`](docs/WIRING.md)
- [`docs/FLOWCHART.md`](docs/FLOWCHART.md)
- [`docs/BOM.md`](docs/BOM.md)
- [`docs/TESTING.md`](docs/TESTING.md)
- [`hardware/pcb/PCB_DESIGN.md`](hardware/pcb/PCB_DESIGN.md)
- [`hardware/enclosure/ENCLOSURE_PLAN.md`](hardware/enclosure/ENCLOSURE_PLAN.md)

## Safety

Use a low-voltage DC pump for student projects. Keep water away from the
ESP32, relay and power supply. Use separate pump power with common ground
where required by the relay module, add a flyback diode across a DC pump if
the relay board does not provide suppression, and never switch mains voltage
without qualified supervision and a properly insulated enclosure.

## Author

Kameshwaran M, BE Electronics and Communication Engineering

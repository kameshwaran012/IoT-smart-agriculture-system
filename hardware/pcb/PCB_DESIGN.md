# PCB Design Plan

This is a fabrication-ready design plan and netlist for drawing the board in
KiCad/EasyEDA. It is not a Gerber package; export Gerbers only after checking
footprints against the exact modules purchased.

## Board specification

| Parameter | Value |
|---|---|
| Board size | 100 mm × 80 mm |
| Layers | 2 |
| Thickness | 1.6 mm |
| Finish | HASL or ENIG |
| Copper | 1 oz logic, wider pours/tracks for pump path |
| Mounting | 4 × M3 holes, 5 mm from edges |
| Silkscreen | Component names, pin labels, polarity, warnings |

## Functional blocks

1. Power input and protection
2. ESP32 DevKit socket headers
3. Sensor connectors
4. OLED I2C header
5. Relay driver / relay module connector
6. Pump screw terminal
7. Wake button and status LED
8. Test points for 3V3, 5V, GND, GPIO26 and ADC inputs

## Netlist

| Net | Connections |
|---|---|
| `3V3` | ESP32 3V3, soil VCC, DHT22 VCC, OLED VCC, LDR top, DHT pull-up |
| `5V_LOGIC` | USB/regulated 5 V, relay module VCC |
| `GND` | ESP32 GND, all sensor GND, OLED GND, relay GND, button |
| `SOIL_ADC` | Soil AOUT → GPIO34 |
| `LDR_ADC` | LDR/10 kΩ divider midpoint → GPIO35 |
| `DHT_DATA` | DHT22 DATA → GPIO4, 10 kΩ pull-up to 3V3 |
| `I2C_SDA` | GPIO21 → OLED SDA |
| `I2C_SCL` | GPIO22 → OLED SCL |
| `RELAY_IN` | GPIO26 → relay module IN |
| `WAKE` | GPIO33 → push button → GND |
| `PUMP_POS` | Pump supply + → relay COM, relay NO → pump + |
| `PUMP_NEG` | Pump − → pump supply − |

## Layout rules

- Keep pump/relay power tracks away from ADC and I2C signals.
- Place decoupling capacitors near ESP32 and sensor connectors.
- Use a ground pour on both layers with stitching vias.
- Keep soil/LDR ADC tracks short and away from relay switching noise.
- Add screw terminals for pump and external power.
- Add polarity marks and a fuse/PTC on pump supply input.
- Add a flyback diode footprint across DC pump terminals.
- Keep antenna end of ESP32 free of copper and enclosure metal.
- Label `PUMP POWER — CHECK VOLTAGE` near the terminal.

## Connector plan

| Connector | Type | Pins |
|---|---|---|
| J1 | Screw terminal | Pump supply +, − |
| J2 | Screw terminal | Pump +, − |
| J3 | JST-XH | Soil sensor VCC/GND/AOUT |
| J4 | JST-XH | DHT22 VCC/DATA/GND |
| J5 | JST-XH | LDR divider |
| J6 | Pin header | OLED VCC/GND/SCL/SDA |
| J7 | Pin header | Relay VCC/GND/IN |

## Pre-fabrication checks

- Verify every footprint with calipers/module datasheets.
- Run ERC and DRC in KiCad/EasyEDA.
- Check relay contact rating exceeds pump voltage/current.
- Print PCB at 1:1 scale and place real components on the paper.
- Export Gerber, drill, BOM and pick-and-place files.
- Order one prototype batch before final enclosure production.

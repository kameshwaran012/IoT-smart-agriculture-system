# Wiring Guide

Disconnect power while wiring. ESP32 GPIO is 3.3 V logic.

## Capacitive soil-moisture sensor

| Sensor pin | Connection |
|---|---|
| VCC | ESP32 3V3 |
| GND | ESP32 GND |
| AOUT | ESP32 GPIO34 |

Calibrate dry/wet ADC values in `config.h`. Insert only the sensing probe
into soil; keep the electronics end dry.

## DHT22

| DHT22 pin | Connection |
|---|---|
| VCC | ESP32 3V3 |
| DATA | ESP32 GPIO4 |
| GND | ESP32 GND |

Add a 10 kΩ pull-up resistor from DATA to 3V3 if the breakout board does not
already include one.

## LDR

```text
3V3 ---- LDR ----+---- 10 kΩ resistor ---- GND
                 |
                 +---- GPIO35
```

## SSD1306 OLED

| OLED pin | Connection |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

## Relay and pump

| Relay pin | Connection |
|---|---|
| VCC | 5 V logic supply, as required by module |
| GND | Common GND |
| IN | ESP32 GPIO26 |

Connect the pump power supply positive through relay COM/NO contacts to the
pump positive; pump negative returns to pump supply negative. The code assumes
an active-LOW relay module (`RELAY_ACTIVE_LOW = true`).

Test first with an LED or multimeter instead of the pump. Confirm the relay
is OFF at boot before connecting water/power to the pump.

## Wake button

Connect a push button between GPIO33 and GND. Internal pull-up is enabled.
This button wakes the ESP32 from deep sleep when deep sleep is enabled.

## Power

Do not power a water pump from the ESP32 3V3 pin. Use a separate suitable
supply for the pump and relay coil. Keep grounds common where the relay module
design requires it, or use full optocoupler isolation according to the module
manual.

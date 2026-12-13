# 3D-Printed Enclosure Plan

## Design goals

- Protect electronics from splashes and dust.
- Keep pump/water connections separated from logic electronics.
- Allow OLED viewing and wake-button access.
- Permit WiFi signal to pass through the enclosure.
- Make sensor and pump cables replaceable.

## Suggested dimensions

| Part | Dimensions |
|---|---|
| Main enclosure | 150 mm × 110 mm × 70 mm |
| Wall thickness | 2.4 mm |
| Lid thickness | 3 mm |
| PCB mounting area | 100 mm × 80 mm |
| OLED window | 28 mm × 16 mm with clear acrylic insert |
| Cable glands | PG7 for sensors, PG9 for pump power |
| Lid screws | 4 × M3 heat-set inserts |

## Internal layout

```text
┌────────────────────────────────────┐
│ OLED window        Wake button     │
│ ┌──────────────┐   ┌────────────┐  │
│ │ ESP32 + PCB  │   │ Relay      │  │
│ └──────────────┘   └────────────┘  │
│ Sensor glands      Pump terminals  │
└────────────────────────────────────┘
```

## Print settings

| Setting | Value |
|---|---|
| Material | PETG preferred outdoors; PLA for indoor demo |
| Layer height | 0.2 mm |
| Walls | 4 |
| Infill | 25–35% gyroid |
| Supports | Only under OLED window/button holes if needed |
| Orientation | Base flat on bed, lid printed separately |

## Weatherproofing

- Add a foam/rubber gasket between lid and base.
- Use cable glands pointing downward where possible.
- Seal OLED window with clear acrylic and silicone.
- Add drip loops in external cables.
- Do not seal the soil probe electronics end inside wet soil.
- For real outdoor use, prefer an IP65 commercial enclosure with a printed
  internal mounting plate.

## CAD modelling steps

1. Model base box and lid in Fusion 360/Tinkercad/FreeCAD.
2. Add PCB standoffs matching 100 × 80 mm board holes.
3. Cut OLED window and button hole.
4. Add cable-gland holes on the lower side wall.
5. Add ventilation slots on the underside, protected from rain.
6. Export STL files for base, lid and mounting plate.
7. Print a small test section to verify OLED/button fit before full print.

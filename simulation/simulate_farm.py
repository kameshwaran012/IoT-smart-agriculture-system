#!/usr/bin/env python3
"""Simulate smart-agriculture telemetry and irrigation decisions."""

import argparse
import json
import math

START_PERCENT = 35.0
STOP_PERCENT = 60.0


def simulated_reading(second: int, pump_on: bool) -> dict:
    soil = max(0.0, min(100.0, 42.0 + 28.0 * math.sin(second / 45.0)))
    if not pump_on and soil <= START_PERCENT:
        pump_on, reason = True, "soil_dry"
    elif pump_on and soil >= STOP_PERCENT:
        pump_on, reason = False, "soil_wet_enough"
    else:
        reason = "auto"
    return {
        "timestamp_ms": second * 1000,
        "soil_moisture_percent": round(soil, 1),
        "temperature_c": round(30.0 + 3.0 * math.sin(second / 50.0), 2),
        "humidity_percent": round(58.0 + 10.0 * math.sin(second / 70.0), 1),
        "light_percent": round(max(0.0, min(100.0,
            58.0 + 38.0 * math.sin(second / 60.0))), 1),
        "pump_on": pump_on,
        "auto_mode": True,
        "pump_reason": reason,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--samples", type=int, default=24)
    parser.add_argument("--interval-seconds", type=int, default=5)
    args = parser.parse_args()
    if args.samples <= 0 or args.interval_seconds <= 0:
        parser.error("samples and interval must be greater than zero")
    rows, pump_on = [], False
    for i in range(args.samples):
        row = simulated_reading(i * args.interval_seconds, pump_on)
        pump_on = row["pump_on"]
        rows.append(row)
    print(json.dumps(rows, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

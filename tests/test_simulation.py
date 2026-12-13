import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "simulation"))
from simulate_farm import simulated_reading


class FarmSimulationTests(unittest.TestCase):
    def test_fields_and_ranges(self):
        for second in range(0, 600, 5):
            row = simulated_reading(second, False)
            self.assertTrue(0 <= row["soil_moisture_percent"] <= 100)
            self.assertTrue(0 <= row["light_percent"] <= 100)
            self.assertIn("pump_on", row)

    def test_irrigation_starts_when_dry(self):
        # Find a dry simulated point and verify the decision logic.
        dry = next(s for s in range(600)
                   if simulated_reading(s, False)["soil_moisture_percent"] <= 35)
        self.assertTrue(simulated_reading(dry, False)["pump_on"])


if __name__ == "__main__":
    unittest.main()

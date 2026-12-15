"""Provisional logic-carrier power and thermal calculations.

All allowances are planning inputs, not measured loads or component ratings.
Motor, solenoid, charger, sonar and other off-carrier branches are excluded.
Run with standard Python. Use --test to check the arithmetic and rail mapping.
"""
import argparse
from dataclasses import dataclass
import math
import unittest

EFFICIENCY = 0.85  # Assumed external converter efficiency at the planning load.
HEADROOM = 1.25  # Planning reserve, not a component derating standard.
COPPER_RESISTIVITY = 1.724e-8  # Ohm metre at 20 C.
COPPER_TEMP_COEFFICIENT = 0.00393  # Per degree C.


@dataclass(frozen=True)
class Load:
    """One external rail load or an explicitly identified sub-load."""
    name: str
    amps: float
    basis: str


@dataclass(frozen=True)
class Rail:
    """A separately supplied carrier input and its downstream loads."""
    name: str
    volts: float
    loads: tuple
    candidate_amps: float | None = None

    @property
    def amps(self):
        """Sum simultaneous planning currents on this rail."""
        return sum(load.amps for load in self.loads)

    @property
    def watts(self):
        """Convert the rail current to output power."""
        return self.volts * self.amps


BOAT = (
    Rail("5V_MAIN", 5, (Load("DevKit", 0.750, "assumed peak allowance"),
                         Load("M100 PRO", 0.100, "assumed allowance"),
                         Load("E22-900T22S", 0.155, "Ebyte published TX reference")), 2.0),
    Rail("3V3_RF", 3.3, (Load("nRF PA/LNA", 0.250, "assumed allowance; module unknown"),), 1.0),
    Rail("3V3_SENSOR", 3.3, (Load("GY-91, INA231, MCP23017", 0.100, "assumed combined allowance"),), 1.0),
)
REMOTE = (
    Rail("SYS_5V", 5, (Load("Waveshare display/controller", 0.450, "Waveshare published reference"),
                        Load("3V3_LOGIC downstream", 0.100, "assumed; linear 5V supply hypothesis"))),
    Rail("5V_E22", 5, (Load("E22-900T22S", 0.155, "Ebyte published TX reference"),)),
    Rail("3V3_RF", 3.3, (Load("nRF PA/LNA", 0.250, "assumed allowance; module unknown"),)),
)


def converter_loss(output_watts, efficiency=EFFICIENCY):
    """Estimate external converter dissipation at the assumed efficiency."""
    if not 0 < efficiency <= 1:
        raise ValueError("Efficiency must be in (0, 1]")
    return output_watts / efficiency - output_watts


def trace_resistance(width_mm, length_mm, copper_um=35, temperature_c=20):
    """Estimate DC resistance of one uniform copper trace, excluding vias."""
    if min(width_mm, length_mm, copper_um) <= 0 or temperature_c < -40:
        raise ValueError("Invalid copper geometry or temperature")
    area_m2 = width_mm * 1e-3 * copper_um * 1e-6
    return COPPER_RESISTIVITY * (1 + COPPER_TEMP_COEFFICIENT * (temperature_c - 20)) * length_mm * 1e-3 / area_m2


def report():
    """Print per-rail headroom, converter losses and battery-side estimates."""
    for label, rails, input_v in (("Boat", BOAT, 9.9), ("Remote", REMOTE, 3.2)):
        print(f"\n{label} logic only | assumed input {input_v:.1f} V")
        for rail in rails:
            rating = (f"; candidate nominal {rail.candidate_amps:.2f} A"
                      if rail.candidate_amps is not None else "; supply rating unselected")
            print(f"  {rail.name}: {rail.amps:.3f} A, {rail.watts:.3f} W, "
                  f"reserve target {rail.amps * HEADROOM:.4f} A, "
                  f"converter loss {converter_loss(rail.watts):.3f} W{rating}")
        output = sum(rail.watts for rail in rails)
        loss = converter_loss(output)
        print(f"  Total {output:.3f} W out; {loss:.3f} W converter loss; "
              f"{(output+loss)/input_v:.3f} A input, {(output+loss)*HEADROOM/input_v:.3f} A with reserve")
    print("\nCopper at 20 C, assumed 35 um, 100 mm one-way")
    for width in (0.50, 0.25):
        print(f"  {width:.2f} mm: {trace_resistance(width, 100):.4f} ohm")
    print("Planning estimates only. No ampacity, temperature rise or battery acceptance is established.")


class BudgetTests(unittest.TestCase):
    """Protect arithmetic and the intended separate-rail topology."""
    def test_totals(self):
        self.assertAlmostEqual(sum(r.watts for r in BOAT), 6.18)
        self.assertAlmostEqual(sum(r.watts for r in REMOTE), 4.35)
        self.assertAlmostEqual(converter_loss(4.35), 4.35 / 0.85 - 4.35)

    def test_rails(self):
        self.assertEqual([r.name for r in BOAT], ["5V_MAIN", "3V3_RF", "3V3_SENSOR"])
        self.assertEqual([r.name for r in REMOTE], ["SYS_5V", "5V_E22", "3V3_RF"])
        self.assertTrue(all(r.amps > 0 and math.isfinite(r.watts) for r in BOAT + REMOTE))
        self.assertTrue(all(r.candidate_amps >= r.amps * HEADROOM for r in BOAT))

    def test_carrier_rail_names(self):
        """Detect a renamed or removed carrier input before using the budget."""
        from carrier_model import boat, remote
        for factory, rails in ((boat, BOAT), (remote, REMOTE)):
            nets = {net for part in factory()[2] for net in part.nets if net}
            self.assertTrue({rail.name for rail in rails} <= nets)

    def test_copper(self):
        self.assertAlmostEqual(trace_resistance(0.5, 100), 0.0985143, places=6)
        self.assertAlmostEqual(trace_resistance(0.25, 100), 2 * trace_resistance(0.5, 100))
        self.assertGreater(trace_resistance(0.5, 100, temperature_c=60), trace_resistance(0.5, 100))

    def test_invalid_inputs(self):
        with self.assertRaises(ValueError):
            converter_loss(1, 0)
        with self.assertRaises(ValueError):
            trace_resistance(0, 100)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true")
    args = parser.parse_args()
    if args.test:
        unittest.main(argv=[__file__])
    else:
        report()

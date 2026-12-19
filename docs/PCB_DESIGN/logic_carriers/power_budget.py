"""Provisional logic-carrier power and thermal calculations.

All allowances are planning inputs, not measured loads or component ratings.
Motor, solenoid, charger, sonar and other off-carrier branches are excluded.
Run with standard Python. Use --test to check the arithmetic and rail mapping.
"""
import argparse
from dataclasses import dataclass, replace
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
    """Carrier input and return, external switch option and downstream loads."""
    name: str
    volts: float
    feed: str
    ground: str
    ilim_kohm: float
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
    Rail("5V_MAIN", 5, "J9.1", "J9.2", 18.7,
         (Load("DevKit", 0.750, "assumed peak allowance"),
          Load("M100 PRO", 0.100, "assumed allowance"),
          Load("E22-900T22S", 0.155, "Ebyte published TX reference")), 2.0),
    Rail("3V3_RF", 3.3, "J10.1", "J10.2", 66.5,
         (Load("nRF PA/LNA", 0.250, "assumed allowance; module unknown"),), 1.0),
    Rail("3V3_SENSOR", 3.3, "J11.1", "J11.2", 165,
         (Load("GY-91, INA231, MCP23017", 0.100, "assumed combined allowance"),), 1.0),
)
REMOTE = (
    Rail("SYS_5V", 5, "J13.2", "J13.1", 32.4,
         (Load("Waveshare display/controller", 0.450, "Waveshare published reference"),
          Load("3V3_LOGIC downstream", 0.100, "assumed; linear 5V supply hypothesis"))),
    Rail("5V_E22", 5, "J13.4", "J13.1", 110,
         (Load("E22-900T22S", 0.155, "Ebyte published TX reference"),)),
    Rail("3V3_RF", 3.3, "J13.3", "J13.1", 66.5,
         (Load("nRF PA/LNA", 0.250, "assumed allowance; module unknown"),)),
)


def switch_window(rail):
    """Screen a hypothetical external TPS2553-1 DBV, never a fuse rating.

    TI SLVS841G equations 1 and 3 give mA with R in kilohms. Apply the
    adverse 1% resistance corner to each bound, following table 9-2.
    """
    r = rail.ilim_kohm
    if not 15 <= r <= 232 or not 2.5 <= rail.volts <= 6.5:
        raise ValueError(f"{rail.feed} outside switch operating range")
    if not rail.loads or any(not math.isfinite(x.amps) or x.amps <= 0 for x in rail.loads):
        raise ValueError(f"{rail.feed} needs a positive load allowance")
    low = 25.230 / (r * 1.01) ** 1.016
    high = 22.980 / (r * .99) ** .94
    if rail.amps * HEADROOM >= low:
        raise ValueError(f"{rail.feed} may trip within the reserved load")
    if high > 1.5:
        raise ValueError(f"{rail.feed} switch window exceeds the 105 C continuous rating")
    if rail.candidate_amps is not None and not high <= rail.candidate_amps:
        raise ValueError(f"{rail.feed} converter may limit before the switch")
    return low, high


def return_windows(rails):
    """Sum per-feed allowances and switch thresholds on each shared return."""
    result = {}
    for rail in rails:
        reserved, upper = result.get(rail.ground, (0, 0))
        result[rail.ground] = (reserved + rail.amps * HEADROOM, upper + switch_window(rail)[1])
    return result


def usb_source_margins(rail):
    """Compare J14's study load and trip floor with two USB source scenarios.

    This only screens capacity. It cannot establish CC behavior, enumeration,
    a compatible port or the absence of other sources of power.
    """
    if rail.name != "SYS_5V" or rail.volts != 5 or rail.feed != "J13.2":
        raise ValueError("J14 requires the dedicated SYS_5V feed")
    return .500 - rail.amps, switch_window(rail)[0] - 1.500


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
    print("OPEN: external protection study only. No fuse, wiring or USB source approved.")
    for label, rails, input_v in (("Boat", BOAT, 9.9), ("Remote", REMOTE, 3.2)):
        print(f"\n{label} logic only | assumed input {input_v:.1f} V")
        for rail in rails:
            rating = (f"; candidate nominal {rail.candidate_amps:.2f} A"
                      if rail.candidate_amps is not None else "; supply rating unselected")
            print(f"  {rail.name}: {rail.amps:.3f} A, {rail.watts:.3f} W, "
                  f"reserve target {rail.amps * HEADROOM:.4f} A, "
                  f"converter loss {converter_loss(rail.watts):.3f} W{rating}")
            low, high = switch_window(rail)
            # 135 milliohms is the DBV data-sheet hot limit. Drop is at
            # planning current, before adding cable, connector and PCB loss.
            print(f"    {rail.feed} via {rail.ilim_kohm:g} kohm ILIM: {low:.4f}-{high:.4f} A, "
                  f"switch drop {rail.amps*135:.1f} mV, "
                  f"converter input with reserve {rail.watts*HEADROOM/(input_v*EFFICIENCY):.4f} A"
                  + (" (requires TJ <= 105 C)" if high > 1.2 else ""))
        for pin, (reserved, upper) in return_windows(rails).items():
            print(f"  {pin} return: {reserved:.5f} A reserved, {upper:.4f} A sum of upper thresholds")
        output = sum(rail.watts for rail in rails)
        loss = converter_loss(output)
        print(f"  Total {output:.3f} W out; {loss:.3f} W converter loss; "
              f"{(output+loss)/input_v:.3f} A input, {(output+loss)*HEADROOM/input_v:.3f} A with reserve")
    load_margin, trip_margin = usb_source_margins(REMOTE[0])
    print(f"J14 HOLD: USB 2.0 configured 500 mA minus load {load_margin*1000:+.0f} mA, "
          f"minimum switch trip minus 1.5 A advertisement {trip_margin*1000:+.0f} mA")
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

    def test_external_switch_windows(self):
        """Check the 1% corners against TI table 9-2, including both RF switches."""
        for rail, low, high in ((BOAT[1], .3512, .4487), (REMOTE[0], .7291, .8821)):
            self.assertEqual(tuple(round(i, 4) for i in switch_window(rail)), (low, high))
        self.assertEqual(switch_window(BOAT[1]), switch_window(REMOTE[2]))
        self.assertEqual(set(return_windows(BOAT)), {"J9.2", "J10.2", "J11.2"})
        reserved, upper = return_windows(REMOTE)["J13.1"]
        self.assertAlmostEqual(reserved, 1.19375)
        self.assertAlmostEqual(upper, 1.6105, places=4)

    def test_display_source(self):
        """Prevent the present 550 mA study from being treated as an approved USB source."""
        load_margin, trip_margin = usb_source_margins(REMOTE[0])
        self.assertAlmostEqual(load_margin, -.050)
        self.assertAlmostEqual(trip_margin, -.7709, places=4)
        with self.assertRaises(ValueError):
            usb_source_margins(REMOTE[1])

    def test_switch_failures(self):
        """Reject overvoltage, bad loads, premature trips and excessive thresholds."""
        for changes in (dict(volts=12.6), dict(ilim_kohm=14), dict(ilim_kohm=20),
                        dict(ilim_kohm=15), dict(candidate_amps=1.3),
                        dict(loads=(Load("unknown", math.nan, "missing"),))):
            with self.assertRaises(ValueError):
                switch_window(replace(BOAT[0], **changes))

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

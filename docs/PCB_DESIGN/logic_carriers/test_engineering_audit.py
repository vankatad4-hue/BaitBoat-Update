"""Regression tests for the independent carrier review rules."""
from dataclasses import replace
import unittest

from carrier_model import boat, remote
from engineering_audit import adapter_target, audit_connections, distance_to_box, overlaps
from remote_stack_audit import study
from engineering_audit import housing, shared_housings


def change(parts, ref, **changes):
    """Return a copy with one part modified for a fault-injection test."""
    return [replace(p, **changes) if p.ref == ref else p for p in parts]


class CarrierAuditTests(unittest.TestCase):
    """Prove common wiring and mechanical mistakes are detected."""

    def setUp(self):
        """Load fresh candidate boards for each mutation."""
        self.b = boat()[2]
        self.r = remote()[2]

    def test_baseline(self):
        """The checked-in harness satisfies the independent contracts."""
        self.assertEqual(audit_connections(self.b, self.r), [])

    def test_mating_parts(self):
        """Reject a footprint with a pitch inconsistent with the series drawing."""
        parts = [p for p in self.b + self.r if housing(p)]
        self.assertEqual(len(parts), 23)
        for p in parts:
            with self.assertRaises(ValueError):
                housing(replace(p, footprint=p.footprint.replace("mm_", "0mm_")))

    def test_cross_board_swaps(self):
        """Identical plugs can swap control pins or reverse the I2C bus."""
        pairs = shared_housings(self.b, self.r)
        self.assertEqual(pairs["J8", "J12"], ("VHR-8N", (1, 5, 6, 7, 8)))
        self.assertEqual(pairs["J4", "J1"], ("XHP-4", (1, 3, 4)))
        fp = next(p.footprint for p in self.b if p.ref == "J4")
        changed = change(self.r, "J2", footprint=fp)
        self.assertTrue(any("Cross-board" in e for e in audit_connections(self.b, changed)))

    def test_reserved_gpio(self):
        """A reserved DevKit pin cannot silently acquire a connection."""
        p = next(p for p in self.b if p.ref == "J2")
        changed = change(self.b, "J2", nets=p.nets[:16] + ("I2C_SDA",) + p.nets[17:])
        self.assertTrue(any("J2.17" in e for e in audit_connections(changed, self.r)))

    def test_swapped_supply(self):
        """Swapping supply domains is rejected."""
        changed = change(self.b, "J10", nets=("5V_MAIN", "GND"))
        self.assertTrue(any("J10" in e for e in audit_connections(changed, self.r)))

    def test_interchangeable_key(self):
        """A matching connector family and size cannot hide a different pinout."""
        fp = next(p.footprint for p in self.r if p.ref == "J2")
        changed = change(self.r, "J3", footprint=fp)
        self.assertTrue(any("interchangeable" in e for e in audit_connections(self.b, changed)))

    def test_radio_default(self):
        """Omitting the CE pull-down invalidates the default-off review."""
        changed = change(self.r, "R5", dnp=True)
        self.assertTrue(any("CE default" in e for e in audit_connections(self.b, changed)))

    def test_adapter_directions(self):
        """Host transmit reaches module receive, and bridge RX receives module TX."""
        self.assertEqual(adapter_target("boat", "J8", 3, "E22_TX"), ("E22 RXD pad 22", "Vendor pad"))
        self.assertEqual(adapter_target("remote", "J12", 4, "E22_RX"), ("E22 TXD pad 23", "Vendor pad"))
        self.assertEqual(adapter_target("remote", "J11", 5, "E22_RX"), ("SC16IS750 RX input", "Signal label"))
        self.assertEqual(adapter_target("remote", "J10", 8, "NRF_CSN"), ("SC18IS606-EVB JP1 SS0", "Vendor label"))
        self.assertEqual(adapter_target("remote", "J10", 3, "I2C_SDA")[0], "SC18IS606-EVB JP2.6 (SDA)")

    def test_e22_pin_order(self):
        """A swapped E22 UART pair invalidates the adapter schedule."""
        p = next(p for p in self.r if p.ref == "J12")
        changed = change(self.r, "J12", nets=p.nets[:2] + (p.nets[3], p.nets[2]) + p.nets[4:])
        self.assertTrue(any("E22 adapter order" in e for e in audit_connections(self.b, changed)))

    def test_filter_and_exclusion(self):
        """Incorrect filtering and excluded outputs are both detected."""
        changed = change(self.r, "R1", nets=("JOY_LX", "MOTOR_PWM"))
        errors = audit_connections(self.b, changed)
        self.assertTrue(any("series filter" in e for e in errors))
        self.assertTrue(any("excluded outputs" in e for e in errors))

    def test_geometry_helpers(self):
        """Screw-clearance math handles corners, edges and overlap."""
        self.assertEqual(distance_to_box(2, 2, (0, 0, 4, 4)), 0)
        self.assertEqual(distance_to_box(7, 8, (0, 0, 4, 4)), 5)
        self.assertTrue(overlaps((0, 0, 2, 2), (1, 1, 3, 3)))
        self.assertFalse(overlaps((0, 0, 2, 2), (2, 0, 3, 2)))

    def test_remote_stack(self):
        """The compact placement clears planning zones and rejects the old outline."""
        self.assertEqual(study(100, 75)[0], [])
        self.assertTrue(study(105, 92)[0])


if __name__ == "__main__":
    unittest.main()

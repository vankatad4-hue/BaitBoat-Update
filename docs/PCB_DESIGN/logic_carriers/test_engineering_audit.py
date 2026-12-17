"""Regression tests for the independent carrier review rules."""
from collections import Counter
import csv
from dataclasses import replace
import io
import unittest

from carrier_model import boat, remote
from engineering_audit import adapter_target, audit_connections, contact_for, distance_to_box, housing, overlaps, shared_housings
from remote_stack_audit import study
from review import tables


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

    def test_optional_pullups(self):
        """Catch fitted, mispowered or additional pull-ups on either line."""
        for index, parts, refs in ((0, self.b, ("R3", "R4")), (1, self.r, ("R7", "R8"))):
            for ref in refs:
                part = next(p for p in parts if p.ref == ref)
                for altered in (change(parts, ref, dnp=False),
                                change(parts, ref, nets=(part.nets[0], "5V_MAIN")),
                                [*parts, replace(part, ref="R99", dnp=False)]):
                    boards = [self.b, self.r]
                    boards[index] = altered
                    self.assertTrue(any("I2C pull-ups" in e for e in audit_connections(*boards)))

    def test_wire_limits(self):
        """Reject thin conductors and insulation outside the crimp barrel range."""
        self.assertFalse(contact_for("VHR-8N").accepts(26, 1.75, 1.85))
        self.assertFalse(contact_for("XHP-4").accepts(26, 0.85, 1.05))
        self.assertFalse(contact_for("PHR-4").accepts(26, 1.05, 0.95))
        self.assertFalse(contact_for("ZHR-4").accepts(26, 0.95, 1.15))
        self.assertTrue(contact_for("ZHR-4").accepts(26, 0.8, 1.1))

    def test_contact_totals(self):
        """Count each carrier terminal once and keep the unverified feed empty."""
        data = tables()
        harness = list(csv.DictReader(io.StringIO(data["HARNESS.csv"])))
        bom = list(csv.DictReader(io.StringIO(data["BOM.csv"])))
        actual = Counter(r["Candidate contact"] for r in harness if r["Candidate contact"])
        self.assertEqual(actual, {"SVH-21T-P1.1": 44, "SXH-001T-P0.6": 70,
                                 "SPH-002T-P0.5S": 14, "SZH-002T-P0.5": 4})
        held = [r for r in harness if r["Carrier end"].startswith("HOLD")]
        self.assertEqual([(r["Label both ends"], r["Pin"], r["Candidate contact"]) for r in held],
                         [("REMOTE-J1", "1", "")])
        self.assertEqual([r["Pin"] for r in harness if r["Label both ends"] == "REMOTE-J1"
                          and "keep J1 unplugged" in r["Carrier end"]], ["2", "3", "4"])
        for r in bom:
            if r["Candidate cable housing"]:
                pins = [p for p in harness if (p["Board"], p["Reference"]) == (r["Board"], r["Reference"])]
                self.assertEqual(sum(p["Candidate contact"] == r["Candidate contact"] for p in pins),
                                 int(r["Planned contacts"]))
                self.assertEqual(len(pins), int(r["Planned contacts"]) + int(r["Held cavities"]))

    def test_adafruit_headers(self):
        """Check all header positions, including reversed axes and SDA/SCL."""
        expected = {
            "J6": "JP5.1 JP5.2 JP5.4 JP5.3 JP2.1 JP2.2 JP2.3 JP2.4 "
                  "JP6.1 JP6.2 JP6.3 JP6.4 JP6.5 JP6.6 JP6.7",
            "J7": "JP5.1 JP5.2 JP5.4 JP5.3 JP2.1 JP2.5",
            "J8": "JP2.1 JP2.2 JP2.4 JP2.3 JP1.5 JP1.4 JP1.3 JP1.2",
        }
        for ref, positions in expected.items():
            nets = next(p.nets for p in self.r if p.ref == ref)
            targets = [adapter_target("remote", ref, i, net)[0] for i, net in enumerate(nets, 1)]
            self.assertEqual([t.split()[-2] for t in targets], positions.split())

    def test_sensor_and_radio_adapters(self):
        """Protect the GY-91 regulator input and distinguish seller pin references."""
        self.assertEqual(adapter_target("boat", "J4", 1, "3V3_SENSOR")[0], "GY-91 VIN")
        for board, ref in (("boat", "J7"), ("remote", "J9")):
            self.assertEqual(adapter_target(board, ref, 1, "3V3_RF"), ("Sirius i5344 pin 2 VCC", "Seller drawing"))
        changed = change(self.b, "J3", nets=("5V_MAIN", "GND", "GNSS_RX", "GNSS_TX", "I2C_SCL", "I2C_SDA"))
        self.assertTrue(any("J3 harness" in e for e in audit_connections(changed, self.r)))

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
        self.assertEqual(adapter_target("remote", "J10", 8, "NRF_CSN"), ("SC18IS606-EVB JP1.7 (-CS0)", "Vendor header"))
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

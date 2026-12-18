"""Regression tests for the independent carrier review rules."""
from collections import Counter
import csv
from dataclasses import replace
import io
import unittest
from unittest.mock import patch

from carrier_model import boat, remote
from engineering_audit import adapter_target, audit_connections, contact_for, distance_to_box, housing, overlaps, shared_housings
from remote_stack_audit import SCAD, Zone, assembly_issues, blocked, controls, study
from review import CABLES, tables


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

    def test_cable_plan_coverage(self):
        """Every JST pin has a transition and hold, including the empty cavity."""
        rows = list(csv.DictReader(io.StringIO(tables()["HARNESS.csv"])))
        cables = [r for r in rows if r["Candidate cable housing"]]
        self.assertEqual(len(cables), 133)
        self.assertEqual(len({r["Label both ends"] for r in cables}), 23)
        for r in cables:
            self.assertTrue(r["Module transition"] and r["Check before mating"])
            self.assertTrue(r["Mating status"].startswith("HOLD"))
            self.assertNotIn(r["Evidence"], ("", "Unmapped", "NC"))
        self.assertTrue(all(not r["Module transition"] for r in rows if not r["Candidate cable housing"]))
        roles = {r["Label both ends"] for r in cables if r["Evidence"] == "Project role only"}
        self.assertEqual(roles, {"BOAT-J9", "BOAT-J10", "BOAT-J11", "REMOTE-J13", "REMOTE-J14",
                                 "REMOTE-J2", "REMOTE-J3", "REMOTE-J4", "REMOTE-J5"})

    def test_cable_plan_drift(self):
        """A missing plan, changed carrier key or orphaned plan must block export."""
        with patch.dict(CABLES):
            del CABLES["BOAT-J3"]
            with self.assertRaisesRegex(ValueError, "BOAT-J3"):
                tables()
        with patch.dict(CABLES, {"REMOTE-J3": CABLES["REMOTE-J2"]}):
            with self.assertRaisesRegex(ValueError, "REMOTE-J3"):
                tables()
        with patch.dict(CABLES, {"BOAT-J99": CABLES["BOAT-J3"]}):
            with self.assertRaisesRegex(ValueError, "BOAT-J99"):
                tables()

    def test_factory_lead_transitions(self):
        """Check the two six-wire leads and H7 against their distinct endpoints."""
        rows = list(csv.DictReader(io.StringIO(tables()["HARNESS.csv"])))
        gps = [r for r in rows if r["Label both ends"] == "BOAT-J3"]
        self.assertTrue(all("SH1.0" in r["Module transition"] for r in gps))
        self.assertEqual([r["Endpoint target"] for r in gps][2:4], ["M100 PRO RX", "M100 PRO TX"])
        expander = [r for r in rows if r["Label both ends"] == "BOAT-J6"]
        self.assertEqual([r["Endpoint target"] for r in expander],
                         [f"Waveshare 15391 H3/H4 pin {p} (MCP23017 {signal})"
                          for p, signal in [(1, "VCC"), (2, "GND"), (4, "SCL"), (3, "SDA")]])
        self.assertTrue(all("INTA (5)" in r["Check before mating"] and
                            "INTB (6)" in r["Check before mating"] for r in expander))
        lcd = [r for r in rows if r["Label both ends"] == "REMOTE-J1"]
        self.assertEqual([r["Endpoint target"] for r in lcd],
                         [f"Waveshare H7 pin {p} ({signal})" for p, signal in
                          enumerate(["I2C_VCC isolated", "GND", "D_SDA", "D_SCL"], 1)])
        self.assertTrue(all(r["Mating status"] == "HOLD - unplugged" for r in lcd))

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

    def test_all_pin_and_population_changes(self):
        """A single incorrectly assigned pin or reversed fit decision must fail."""
        for i, parts in enumerate((self.b, self.r)):
            for part in parts:
                boards = [self.b, self.r]
                with self.subTest(board=i, ref=part.ref, field="DNP"):
                    boards[i] = change(parts, part.ref, dnp=not part.dnp)
                    self.assertTrue(audit_connections(*boards))
                for index, net in enumerate(part.nets):
                    with self.subTest(board=i, ref=part.ref, pin=index+1):
                        nets = list(part.nets)
                        nets[index] = "GND" if net != "GND" else "3V3_RF"
                        boards[i] = change(parts, part.ref, nets=tuple(nets))
                        self.assertTrue(audit_connections(*boards))

    def test_remote_key_and_service_clearances(self):
        """Reproduce the previous converter overlap and an obstructed USB plug."""
        _, _, _, _, _, polygon, p = study(100, 75)
        source = SCAD.read_text(encoding="utf-8-sig")
        previous = Zone("converter", 71, -71, 38, 24)
        self.assertIn("OK approaches converter", assembly_issues(p, polygon, [previous], source))
        low_usb = {**p, "usb_z": 33}
        self.assertTrue(any("USB" in e for e in assembly_issues(low_usb, polygon, [], source)))
        old_stick = Zone("stick", 108, 66, 40, 40)
        self.assertTrue(any("outline" in e for e in assembly_issues(p, polygon, [old_stick], source)))
        keys = {key: (x, y) for key, x, y, _ in controls(p)}
        self.assertEqual(len(set(keys.values())), 12)
        self.assertLess(keys["OK"][0], keys["Back"][0])

    def test_mesh_probes(self):
        """Exercise face and lower-wall probes without requiring a local renderer."""
        face = [((0, 0, 0), (0, 2, 0), (2, 0, 0))]
        wall = [((0, -93, 0), (2, -93, 0), (0, -93, 2))]
        self.assertTrue(blocked(face, .5, .5))
        self.assertFalse(blocked(face, 1.5, 1.5))
        self.assertTrue(blocked(wall, .5, .5, True))
        self.assertFalse(blocked(wall, .5, .5))


if __name__ == "__main__":
    unittest.main()

"""Regression tests for the independent carrier review rules."""
from collections import Counter
import csv
from dataclasses import replace
import io
import unittest
from unittest.mock import patch

from carrier_model import boat, remote
from engineering_audit import (E22_PADS, adapter_target, audit_connections, contact_for, distance_to_box,
                               header_geometry, housing, jumper_obstacles, overlaps, shared_housings)
from remote_stack_audit import SCAD, Zone, assembly_issues, blocked, check_bed, controls, study
from review import CABLES, SERVICE_PAIRS, carrier_flow, service_parts, signal_peers, tables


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

    def test_jumper_body(self):
        """A larger trial shunt first reaches C1/R1, then the input connector."""
        boxes = {"JP1": (5.635, 62.435, 11.815, 66.065),
                 "C1": (3.255, 59.975, 6.745, 62.025), "R1": (11.275, 60.005, 14.725, 61.995),
                 "J9": (7.505, 67.755, 16.455, 77.345)}
        self.assertEqual(jumper_obstacles(boxes), [])
        self.assertEqual(jumper_obstacles(boxes, depth=5), ["C1", "R1"])
        self.assertIn("J9", jumper_obstacles(boxes, depth=7.1))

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

    def test_inline_pairs(self):
        """Check all 34 straight-through circuits, source ends and spare cavities."""
        expected = {
            # Carrier tail, module tail and the unpopulated positions on both.
            "BOAT-J9": ("43020-0201", "43025-0200", "None"),
            "BOAT-J10": ("XARR-03VF", "XAP-03V-1", "3"),
            "BOAT-J11": ("PNIRR-03VF", "PNIRP-03V-S", "3"),
            "REMOTE-J2": ("PNIRP-05V-S", "PNIRR-05VF", "5"),
            "REMOTE-J3": ("XAP-07V-1", "XARR-07V", "5 6 7"),
            "REMOTE-J4": ("PNIRP-10V-S", "PNIRR-10VF", "6 7 8 9 10"),
            "REMOTE-J5": ("XAP-11V-1", "XARR-11V", "10 11"),
            "REMOTE-J13": ("43020-0401", "43025-0400", "None"),
            "REMOTE-J14": ("43645-0200", "43640-0201", "None"),
        }
        counts = Counter()
        for row in csv.DictReader(io.StringIO(tables()["HARNESS.csv"])):
            label, circuit = row["Label both ends"], row["Service circuit both halves"]
            if label not in expected:
                self.assertFalse(circuit)
                continue
            self.assertEqual(circuit, row["Pin"])
            self.assertEqual((row["Service carrier tail housing"], row["Service module tail housing"],
                              row["Empty service cavities both halves"]), expected[label])
            counts.update((row["Service carrier tail contact"], row["Service module tail contact"]))
        self.assertEqual(counts, {"43030-0007": 8, "43031-0007": 8,
                                  "SXA-001T-P0.6": 15, "SXAM-001T-P0.6": 15,
                                  "SPND-002T-C0.5": 11, "SPNI-002T-P0.5": 11})

    def test_service_swap_risks(self):
        """Reject cross-board, carrier and factory-lead lookalikes or missing pairs."""
        example = SERVICE_PAIRS["REMOTE-J14"]
        # A copied cross-board pair, then lookalikes for XH-2 and PH2.0-6.
        for label, other in (("REMOTE-J14", SERVICE_PAIRS["BOAT-J9"]),
                             ("BOAT-J10", SERVICE_PAIRS["BOAT-J10"]._replace(cavities=2)),
                             ("BOAT-J11", SERVICE_PAIRS["BOAT-J11"]._replace(cavities=6))):
            with patch.dict(SERVICE_PAIRS, {label: other}):
                with self.assertRaisesRegex(ValueError, "swap risk"):
                    tables()
        with patch.dict(SERVICE_PAIRS):
            del SERVICE_PAIRS["REMOTE-J14"]
            with self.assertRaisesRegex(ValueError, "service endpoint"):
                tables()
        with self.assertRaisesRegex(ValueError, "cavity count"):
            service_parts("REMOTE-J14", example, contact_for("VHR-2N"), 3)

    def test_service_wire(self):
        """Check wire gauge and full insulation tolerance at the second crimp."""
        pair = SERVICE_PAIRS["BOAT-J9"]
        for crimp in (contact_for("XHP-2"), replace(contact_for("VHR-2N"), od_mm=1.81),
                      replace(contact_for("VHR-2N"), od_mm=float("nan"))):
            with self.assertRaisesRegex(ValueError, "service wire"):
                service_parts("BOAT-J9", pair, crimp, 2)

    def test_jst_pad_positions_and_heights(self):
        """Check all top-view cable positions and representative mated heights."""
        expected = {"VHR": (3.96, 16.5), "XHP": (2.5, 9.8), "PHR": (2, 8), "ZHR": (1.5, 5.6)}
        rows = {(r["Label both ends"], int(r["Pin"])): r
                for r in csv.DictReader(io.StringIO(tables()["HARNESS.csv"])) if r["Label both ends"]}
        for name, parts in (("BOAT", self.b), ("REMOTE", self.r)):
            for part in parts:
                if not housing(part):
                    continue
                shape = header_geometry(part)
                pitch, height = expected[housing(part).split("-")[0]]
                for pin in range(1, len(part.nets)+1):
                    row = rows.pop((name+"-"+part.ref, pin))
                    self.assertAlmostEqual(float(row["PCB top X mm"]), part.x+(pin-1)*pitch)
                    self.assertEqual(float(row["PCB top Y mm"]), part.y)
                    self.assertEqual(float(row["Mated height mm"]), height)
                    self.assertEqual(float(row["Height with 10 mm wire exit mm"]), height+10)
                with self.assertRaises(ValueError):
                    shape.point(replace(part, angle=180), 1)
                with self.assertRaises(ValueError):
                    shape.point(part, len(part.nets)+1)
        self.assertFalse(rows)

    def test_signal_peers(self):
        """Verify the two radio links, STOP and four resistive joystick paths end to end."""
        boat_map = signal_peers("boat", self.b)
        remote_map = signal_peers("remote", self.r)
        self.assertEqual((len(boat_map), len(remote_map)), (26, 54))
        self.assertEqual(boat_map["J3.3"], "J1.4")
        self.assertEqual(boat_map["J8.3"], "J1.10")
        for src, dst in (("J4.5", "J6.8"), ("J5.9", "J7.6"), ("J7.5", "J9.7"),
                         ("J9.6", "J10.8"), ("J11.5", "J12.4"), ("J11.6", "J12.3")):
            self.assertEqual((remote_map[src], remote_map[dst]), (dst, src))
        for i, pin in enumerate(("J2.3", "J2.4", "J3.3", "J3.4"), 1):
            self.assertEqual(remote_map[pin], f"J8.{4+i} via R{i} (1k)")

    def test_peer_failures(self):
        """Reject a missing receiver, duplicate sender, absent filter or unknown signal."""
        bad = [p for p in self.r if p.ref != "J12"]
        for parts in (bad, [*bad, next(p for p in self.r if p.ref == "J11")],
                      change(self.r, "R1", dnp=True)):
            with self.assertRaises(ValueError):
                signal_peers("remote", parts)
        with self.assertRaises(ValueError):
            carrier_flow("REMOTE-J14", "UNKNOWN")

    def test_flow_and_holds(self):
        """Distinguish supply direction from logic levels and keep both display cables off."""
        rows = {(r["Label both ends"], r["Pin"]): r
                for r in csv.DictReader(io.StringIO(tables()["HARNESS.csv"])) if r["Label both ends"]}
        self.assertEqual({label for (label, _), r in rows.items() if r["Mating status"] == "HOLD - unplugged"},
                         {"REMOTE-J1", "REMOTE-J14"})
        self.assertEqual(rows["REMOTE-J1", "1"]["Signal or power flow"], "Empty cavity")
        self.assertEqual(rows["BOAT-J9", "1"]["Signal or power flow"], "Module to carrier")
        self.assertEqual(rows["REMOTE-J14", "1"]["Signal or power flow"], "Carrier to module")
        for label in ("BOAT-J8", "REMOTE-J12"):
            self.assertIn("pad 3 NC", rows[label, "2"]["Endpoint target"])
            self.assertEqual(rows[label, "3"]["Proposed domain"], "3.3 V logic target")
            self.assertEqual(rows[label, "3"]["Signal or power flow"], "Carrier to module")
            self.assertEqual(rows[label, "4"]["Signal or power flow"], "Module to carrier")
        self.assertTrue(all(r["Signal or power flow"] and r["Proposed domain"] for r in rows.values()))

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

    def test_radio_endpoint_drawing_order(self):
        """Check each cable against the reviewed module, including the two E22 wire orders."""
        cables = {}
        for row in csv.DictReader(io.StringIO(tables()["HARNESS.csv"])):
            cables.setdefault(row["Label both ends"], []).append(row)
        for cable in ("BOAT-J7", "REMOTE-J9"):
            self.assertEqual([r["Endpoint target"].split()[3] for r in cables[cable]],
                             ["2", "1", "5", "6", "7", "4", "3"])
        for cable, controls in (("BOAT-J8", [1, 24, 20, 21]), ("REMOTE-J12", [20, 21, 24, 1])):
            pins = cables[cable]
            self.assertIn("Manual rev 2.0", pins[1]["Evidence"])
            self.assertIn("2/8/11/13/14/15/16/19/26, pad 3 NC", pins[1]["Endpoint target"])
            self.assertTrue(all("Leave module pad 3 NC" in r["Check before mating"] and
                                r["Mating status"].startswith("HOLD") for r in pins))
            self.assertEqual([int(r["Endpoint target"].split()[-1]) for r in pins if r["Net"] != "GND"],
                             [25, 22, 23, *controls])
        self.assertEqual([r["Endpoint target"].split()[1] for r in cables["REMOTE-J10"]],
                         ["JP2.5", "JP2.4", "JP2.6", "JP2.3", "JP1.2", "JP1.3", "JP1.4", "JP1.7"])

    def test_e22_pad_exclusions(self):
        """Block a grounded disputed pad, a missing common ground and stray signal assignments."""
        for change in ({"GND": (*E22_PADS["GND"], 3)}, {"GND": E22_PADS["GND"][:-1]},
                       {"VCC": (3,)}, {"TXD": (23, 3)}, {"RXD": (6,)},
                       {"NRST": (9,)}, {"AUX": (12,)}, {"M0": (21,)}, {"EXTRA": (3,)}):
            with self.subTest(change=change), patch.dict(E22_PADS, change):
                self.assertTrue(any("E22" in e for e in audit_connections(self.b, self.r)))
                with self.assertRaisesRegex(ValueError, "E22"):
                    tables()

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

    def test_mounting_faults(self):
        """Catch shifted hardware, strap slots too small for webbing and joint clashes."""
        errors, board, _, _, _, polygon, p = study(100, 75)
        self.assertEqual(errors, [])
        source = SCAD.read_text(encoding="utf-8-sig")
        for field, value, message in (("tray_base", 2, "Cradle wall"), ("strap_slot", 11, "strap slots"),
                                      ("pack_y", -56, "seating plane"), ("ear_x", 46, "Cradle approaches"),
                                      ("seam_gap", 0, "Split geometry"), ("seam_x", 47, "Join bar clashes"),
                                      ("lid_points", [[10, 5], [10, 5], [20, 7]], "six distinct")):
            with self.subTest(field=field):
                issues = assembly_issues({**p, field: value}, polygon, [board], source)
                self.assertTrue(any(message in issue for issue in issues), issues)

    def test_bed_margin(self):
        """Use true spans for off-center print exports and reject oversize parts on either axis."""
        shape = [((-155, -108, 0), (-61, 101, 0), (-100, 100, 66.5))]
        check_bed(shape, "wing")
        with self.assertRaises(ValueError):
            check_bed(shape, "wing", border=6)
        with self.assertRaises(ValueError):
            check_bed([((-155, 0, 0), (155, 10, 0), (0, 5, 0))], "full panel")

    def test_waveshare_depth(self):
        """Check both carrier faces, including the lateral exit beside the H7 spine."""
        from remote_stack_audit import display_fit, scad_parameters
        p, _ = scad_parameters()
        errors, gaps = display_fit(p)
        self.assertFalse(errors)
        self.assertEqual(len(gaps), 14)
        self.assertAlmostEqual(min(gaps.values()), 5.4)
        self.assertTrue(any("Waveshare" in e for e in display_fit(p, seat=15)[0]))
        self.assertTrue(any("rear floor" in e for e in display_fit(p, seat=36)[0]))
        self.assertTrue(any("Waveshare" in e for e in display_fit(p, header_escape=14)[0]))
        self.assertTrue(any("H7" in e for e in display_fit(p, header_width=7)[0]))
        self.assertFalse(display_fit(p, header_width=7, header_escape=7)[0])

    def test_display_plug_access(self):
        """Keep both USB ports clear of the angled bridges and split-panel fasteners."""
        from remote_stack_audit import bridge_gap, display_fit, plug_envelopes, scad_parameters
        p, _ = scad_parameters()
        self.assertFalse(display_fit(p, plug_width=12.35, plug_height=6.5)[0])
        self.assertAlmostEqual(min(bridge_gap(plug) for plug, _ in plug_envelopes()), 1.04, places=2)
        self.assertTrue(any("TYPE_C2" in e for e in display_fit(p, plug_width=14)[0]))
        self.assertTrue(any("TYPE_C1" in e for e in display_fit(p, plug_height=7.5)[0]))
        self.assertTrue(any("shoulder" in e for e in display_fit(p, shoulder=0)[0]))
        self.assertTrue(any("seam" in e for e in display_fit(p, seam_extra=3)[0]))
        self.assertTrue(any("stick" in e for e in display_fit(p, projection=25)[0]))
        self.assertTrue(any("service" in e for e in display_fit({**p, "usb_w": 13})[0]))
        self.assertTrue(any("aperture" in e for e in display_fit({**p, "screen_h": 68})[0]))
        with self.assertRaises(ValueError):
            display_fit(p, plug_width=float("nan"))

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

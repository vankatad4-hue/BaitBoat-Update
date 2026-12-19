"""Screen carrier currents, shared I2C pull-ups and Remote power-zone clearances.

All currents and envelopes are planning assumptions. This is not a connector,
thermal, regulator or assembly qualification.
"""
import argparse
from collections import defaultdict
from dataclasses import replace
import math
import re
import unittest

from carrier_model import boat, remote
from engineering_audit import contact_for, housing
from power_budget import BOAT, REMOTE, HEADROOM
from remote_stack_audit import BOARD_CENTER, SCAD, Zone, inside, separation, study
from shared_path_review import BOAT_PATHS, REMOTE_PATHS

# Reference ratings for genuine JST contacts with the stated wire. Actual
# mating parts, crimps, ambient and populated circuit count remain unverified.
RATINGS = {"VH": (10.0, "AWG 16"), "XH": (3.0, "AWG 22"),
           "PH": (2.0, "AWG 24"), "ZH": (1.0, "AWG 26")}
# One line on the H7 side of M1. Assume H8=3V3, two #5346 expanders,
# one #1085 ADC, JP4 links removed, no J11 pulls and R7/R8 unpopulated.
H7_PULLS = (4700, 10000, 10000, 10000)
HOST_PULLS = (4700,)  # Other side of M1, LOW load only in the H7 calculation.

# Nominal module feeds and planning pins. 5V_MAIN reaches the DevKit through
# JP1. Neither a 5 V board feed nor a 3.3 V VIN proves the I2C pull-up rail.
BOAT_BUS_FEEDS = {"J1.21": "DEVKIT_5V", "J3.1": "5V_MAIN",
                  "J4.1": "3V3_SENSOR", "J5.1": "3V3_SENSOR", "J6.1": "3V3_SENSOR"}
BOAT_BUS_PORTS = {pin.split(".")[0] for pin in BOAT_BUS_FEEDS}


def i2c_line_budget(local_ohms, far_ohms=(), down_ohms=()):
    """Estimate one line's pull-up, LOW load, HIGH voltage and RC ceilings.

    TI SLVA689A, equations 1 and 5. Treat M1 as conducting at LOW, but
    do not collapse the two segments into one RC for the rising edge.
    This is a nominal sensitivity study, not a bus acceptance test.
    """
    local, far, down = map(tuple, (local_ohms, far_ohms, down_ohms))
    if not local or any(r is None or not math.isfinite(r) or r <= 0 for r in local + far + down):
        raise ValueError("Provide known positive resistances and at least one local pull-up")
    conductance = sum(1 / r for r in local)
    # Conservatively ignore the local pull-down's assistance at VOL=0.4 V.
    sink_ma = 1000 * (3.3 - 0.4) * (conductance + sum(1 / r for r in far))
    # The #1085 ADDR-to-SDA strap puts a 10k path to ground on SDA.
    # Use the divider's final voltage and Thevenin resistance for the
    # 30%-70% rise. With no pull-down the logarithm reduces to 0.8473.
    total = conductance + sum(1 / r for r in down)
    high = conductance / total
    if high <= 0.7:
        raise ValueError("Line cannot reach 70 percent of the supply")
    factor = math.log((high - 0.3) / (high - 0.7))
    standard_pf, fast_pf = (min(400, ns * 1000 * total / factor)
                            for ns in (1000, 300))
    return 1 / conductance, sink_ma, 3.3 * high, standard_pf, fast_pf


def pin_net(parts, pin):
    """Resolve a carrier-side pin and reject absent or unconnected positions."""
    ref, number = pin.split(".")
    part = next((p for p in parts if p.ref == ref), None)
    if part is None or not number.isdigit() or not 1 <= int(number) <= len(part.nets):
        raise ValueError(f"Unknown pin {pin}")
    net = part.nets[int(number)-1]
    if net is None:
        raise ValueError(f"Unconnected pin {pin}")
    return net


def boat_bus_power(parts, currents):
    """Reconcile the shared bus connectors, feed pins and sensor load allowance."""
    for line in ("I2C_SCL", "I2C_SDA"):
        if {p.ref for p in parts if p.ref.startswith("J") and line in p.nets} != BOAT_BUS_PORTS:
            raise ValueError(f"Update Boat {line} pull-up inventory for changed connectors")
    rails = {rail.name: rail for rail in BOAT}
    rows = []
    for pin, net in BOAT_BUS_FEEDS.items():
        if pin_net(parts, pin) != net:
            raise ValueError(f"Check Boat {pin} supply against {net}")
        source = "5V_MAIN" if net == "DEVKIT_5V" else net
        rows.append((pin, rails[source].volts, currents[pin]))
    sensor_amps = sum(amps for pin, _, amps in rows if BOAT_BUS_FEEDS[pin] == "3V3_SENSOR")
    if not math.isclose(sensor_amps, rails["3V3_SENSOR"].amps):
        raise ValueError("J4-J6 allowances disagree with the Boat sensor budget")
    return rows


def boat_line_budget(pulls):
    """Screen SDA or SCL separately, with optional carrier R3/R4 left empty.

    Map every connector to (pull-up supply in volts, equivalent ohms) or
    () for deliberately absent pulls. Unknowns cannot count as open circuits.
    A translator or another voltage domain requires a separate model.
    """
    if set(pulls) != BOAT_BUS_PORTS:
        raise ValueError("Incomplete or unexpected Boat pull-up inventory")
    resistors = []
    for ref, pull in pulls.items():
        if pull == ():
            continue
        if (not isinstance(pull, tuple) or len(pull) != 2 or pull[0] != 3.3
                or type(pull[1]) not in (int, float)):
            raise ValueError(f"{ref} needs a known direct 3.3 V pull-up or separate review")
        resistors.append(pull[1])
    return i2c_line_budget(resistors)


def boat_bus_report():
    """Compare the published J6 subset with hypothetical unverified load cases."""
    parts = boat()[2]
    currents = contact_currents(parts, BOAT_PATHS)
    print("  Boat: OPEN, verify actual pulls, LOW levels, capacitance and power sequencing")
    for pin, volts, amps in boat_bus_power(parts, currents):
        print(f"    {pin} {volts:g} V supply, {amps*1000:g} mA allowance, "
              f"{amps*1000*HEADROOM:g} mA with reserve")
    # J6 has a 10k pull-up per line on the Waveshare schematic. The other
    # connectors contribute no pull-ups in the first illustrative case.
    subset = {"J1": (), "J3": (), "J4": (), "J5": (), "J6": (3.3, 10000)}
    for label, extra in (("J6 reference only", {}),
                         ("J6 plus hypothetical 4k7 each on J4/J5", {"J4": 4700, "J5": 4700}),
                         ("J6 plus hypothetical 2k2 each on J3-J5", {"J3": 2200, "J4": 2200, "J5": 2200})):
        pulls = {**subset, **{ref: (3.3, r) for ref, r in extra.items()}}
        ohms, ma, _, std, fast = boat_line_budget(pulls)
        print(f"    {label}: {ohms:.0f} ohm, {ma:.3f} mA at LOW, "
              f"100/400 kHz ceilings {std:.1f}/{fast:.1f} pF"
              + (" (exceeds 3 mA reference)" if ma > 3 else ""))


def check_feeds(parts, paths, remote_board):
    """Match branch sources and returns to the budget before adding any loads."""
    rails = REMOTE if remote_board else BOAT
    expected = {r.name: (r.feed, r.ground, r.amps) for r in rails}
    if remote_board:
        # A hypothetical downstream supply, not a fourth converter input.
        expected["3V3_LOGIC"] = ("J1.1", None, .100)
    if len(paths) != len(expected) + 1 or sum(name == "GND" for name, *_ in paths) != 1:
        raise ValueError("Missing or repeated supply or return path")
    returns = {}
    for name, sources, loads, ties in paths:
        if any(not math.isfinite(a) or a < 0 for _, a in loads):
            raise ValueError(f"Invalid load on {name}")
        if len({pin for pin, _ in loads}) != len(loads):
            raise ValueError(f"Repeated load on {name}")
        if name == "GND":
            grounds = {r.ground for r in rails}
            if len(sources) != len(grounds) or set(sources) != grounds:
                raise ValueError("Wrong supply return connector")
            for pin in grounds | {pin for pin, _ in loads}:
                if pin_net(parts, pin) != "GND":
                    raise ValueError(f"Wrong return net at {pin}")
            required = (("J1.2", "J14.2"),) if remote_board else ()
        else:
            rail = name.split(" + ")[0]
            if rail not in expected:
                raise ValueError(f"Unbudgeted or repeated rail {rail}")
            feed, ground, amps = expected.pop(rail)
            if sources != (feed,) or pin_net(parts, feed) != rail:
                raise ValueError(f"Wrong input for {rail}")
            if not math.isclose(sum(a for _, a in loads), amps):
                raise ValueError(f"Load disagrees with {rail} allowance")
            if ground:
                returns[feed] = ground
            required = (("JP1.1", "JP1.2"),) if rail == "5V_MAIN" else ()
        if ties != required:
            raise ValueError(f"Check isolation and return links on {name}")
    return returns


def signal_crossings(parts, remote_board=False):
    """List direct shared signal nets between independently powered headers.

    Treat JP1 as open and the Remote H7 feed cavity as empty. A shared
    signal is an exposure to investigate, not proof of current flow.
    """
    power = {r.name for r in (REMOTE if remote_board else BOAT)}
    power.add("3V3_LOGIC" if remote_board else "DEVKIT_5V")
    signals = defaultdict(set)
    for part in parts:
        if not re.fullmatch(r"J\d+", part.ref):
            continue
        domains = power.intersection(part.nets)
        if remote_board and part.ref == "J1":
            domains = {"H7"}
        if len(domains) != 1:  # Skip power distribution and passive contacts.
            continue
        for net in part.nets:
            if net and net != "GND" and net not in power:
                signals[net].update(domains)
    return {net: rails for net, rails in signals.items() if len(rails) > 1}


def contact_currents(parts, paths, remote_board=False):
    """Assign simultaneous rail loads to supply and explicit return contacts."""
    current = defaultdict(float)
    returns = check_feeds(parts, paths, remote_board)
    ground_loads = {}
    for name, sources, loads, ties in paths:
        if name == "GND":
            continue
        source = sources[0]
        allowed = set(name.split(" + "))
        for pin in (source, *(p for p, _ in loads)):
            if pin_net(parts, pin) not in allowed:
                raise ValueError(f"{pin} is not on {name}")
        total = sum(amps for _, amps in loads)
        current[source] += total
        for pin, amps in loads:
            current[pin] += amps
            ref = pin.split(".")[0]
            ground_index = "22" if pin == "J1.21" else "2"
            ground = f"{ref}.{ground_index}"
            if pin_net(parts, ground) != "GND":
                raise ValueError(f"Check return mapping for {pin}")
            if remote_board and pin == "J14.1":
                # The display takes part of SYS_5V directly. The logic share
                # returns through J1.2 and then J14.2 in the tie below.
                logic = next(sum(i for _, i in ls) for n, ss, ls, _ in paths
                             if n == "3V3_LOGIC")
                if logic > amps:
                    raise ValueError("Logic load exceeds the SYS_5V allowance")
                amps -= logic
            if ground in ground_loads:
                raise ValueError(f"Duplicate load return at {ground}")
            ground_loads[ground] = amps
            current[ground] += amps
        for a, b in ties:
            if pin_net(parts, a) in allowed and pin_net(parts, b) in allowed:
                source_net = pin_net(parts, source)
                other_net = pin_net(parts, b) if pin_net(parts, a) == source_net else pin_net(parts, a)
                through = sum(i for p, i in loads if pin_net(parts, p) == other_net)
                current[a] += through
                current[b] += through
            else:
                raise ValueError(f"Unexpected tie {a} to {b}")
        if source in returns:
            current[returns[source]] += total
    actual = dict(next(loads for name, _, loads, _ in paths if name == "GND"))
    if actual.keys() != ground_loads.keys() or any(
            not math.isclose(amps, actual[pin]) for pin, amps in ground_loads.items()):
        raise ValueError("Supply and assigned load returns disagree")
    if remote_board:
        # The Remote logic return traverses J1.2 to J14.2.
        logic = next(sum(i for _, i in ls) for n, ss, ls, _ in paths if n == "3V3_LOGIC")
        ground_ties = next(ties for n, ss, ls, ties in paths if n == "GND")
        for a, b in ground_ties:
            if pin_net(parts, a) != "GND" or pin_net(parts, b) != "GND":
                raise ValueError(f"Unexpected ground tie {a} to {b}")
            current[a] += logic
            current[b] += logic
    for pin in current:
        pin_net(parts, pin)
    return dict(current)


def family_rating(footprint):
    """Return a conditional series rating, leaving other connectors unrated."""
    match = re.search(r"JST_(VH|XH|PH|ZH)_", footprint)
    return (match.group(1), RATINGS[match.group(1)]) if match else (None, None)


def screen_contact(amps, rating):
    """Compare reserved current with a reference rating for preliminary screening."""
    if amps < 0 or (rating is not None and rating <= 0):
        raise ValueError("Invalid contact current or rating")
    if rating is None:
        return "unrated"
    return "above reference" if amps * HEADROOM > rating else "within reference"


def logic_source_blockers(h8, spare_amps=None, sequencing_verified=False):
    """List unresolved checks for the Waveshare H8/H7 logic supply candidate."""
    required = sum(i for n, _, loads, _ in REMOTE_PATHS if n == "3V3_LOGIC"
                   for _, i in loads) * HEADROOM
    issues = []
    if h8 != "3V3":
        issues.append("Verify H8 at 3V3 before mating J1, including SDA and SCL")
    if spare_amps is None or not math.isfinite(spare_amps) or spare_amps < required:
        issues.append(f"Verify at least {required:.4f} A spare capacity after onboard loads")
    if not sequencing_verified:
        issues.append("Verify power sequencing and backfeed with all interfaces connected")
    return issues


def power_envelopes(source):
    """Read the tagged SCAD power placeholders as front-view rectangles."""
    pattern = (r"^\s*block\(\s*(-?[\d.]+)\s*,\s*(-?[\d.]+)\s*,"
               r"\s*([\d.]+)\s*,\s*([\d.]+)\s*,[^\n]*//\s*review-envelope:\s*(\w+)")
    zones = {}
    for x, y, w, h, name in re.findall(pattern, source, re.MULTILINE):
        if name in zones or min(float(w), float(h)) <= 0:
            raise ValueError(f"Invalid or duplicate envelope {name}")
        zones[name] = Zone(name, float(x), float(y), float(w), float(h))
    if set(zones) != {"battery", "charge", "converter", "distribution"}:
        raise ValueError("Update the tagged SCAD power envelopes")
    return zones


def clearance_rows():
    """Return planar gaps only, since real component depths are unknown."""
    _, size, _, _ = remote()
    board = Zone("carrier", *BOARD_CENTER, *size)
    zones = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
    return [(name, separation(board.box(), zone.box())) for name, zone in zones.items()]


def power_zone_gaps():
    """Return planar separation of the battery from nearby power placeholders."""
    zones = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
    return [(name, separation(zones["battery"].box(), zones[name].box()))
            for name in ("charge", "converter", "distribution")]


def placement_issues(zones=None):
    """Check nominal power blocks against the carrier, other blocks and shell."""
    if zones is None:
        zones = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
    _, size, _, _ = remote()
    _, board, display, obstacles, _, polygon, _ = study(*size)
    pack = next(z for z in obstacles if z.name == "1S4P pack")
    if zones["battery"].box() != pack.box():
        raise ValueError("Update the stack study to match the SCAD battery envelope")
    checks = [board, display, *(z for z in obstacles if z is not pack)]
    issues = []
    for zone in zones.values():
        l, b, r, t = zone.box()
        if not all(inside(p, polygon) for p in ((l, b), (l, t), (r, b), (r, t))):
            issues.append(f"{zone.name} extends beyond the conservative shell outline")
        for other in checks:
            if separation(zone.box(), other.box()) == 0:
                issues.append(f"{zone.name} overlaps or touches {other.name} in plan")
        checks.append(zone)
    return issues


def report():
    """Print contact screening and unresolved physical assumptions."""
    for label, model, paths, is_remote in (("Boat", boat, BOAT_PATHS, False),
                                            ("Remote", remote, REMOTE_PATHS, True)):
        _, _, parts, _ = model()
        currents = contact_currents(parts, paths, is_remote)
        by_ref = {p.ref: p for p in parts}
        print(f"\n{label} possible signal backfeed paths with service links open")
        for net, domains in sorted(signal_crossings(parts, is_remote).items()):
            print(f"  {net}: {' / '.join(sorted(domains))}")
        print(f"\n{label} contact screening, 25% planning reserve")
        for pin, amps in sorted(currents.items(), key=lambda item: (
                re.match(r"[A-Z]+", item[0]).group(),  # Connector family
                int(re.search(r"\d+", item[0]).group()), int(item[0].split(".")[1]))):
            part = by_ref[pin.split(".")[0]]
            family, rating = family_rating(part.footprint)
            mate = housing(part)
            wire = f"AWG {contact_for(mate).awg}" if mate else None
            # A series maximum specified with thicker wire cannot qualify
            # the narrower gauge selected for this provisional harness.
            amps_rating = rating[0] if rating and wire == rating[1] else None
            reference = f"{family} {rating[0]:g} A {rating[1]}" if rating else "no rating"
            if wire:
                reference += f" reference, proposed {wire}"
            print(f"  {pin:8} {amps:.4f} A -> {amps*HEADROOM:.4f} A  "
                  f"{reference}, {screen_contact(amps, amps_rating)}")
    print("\nI2C per line at 3.3 V, nominal only. Actual loads and capacitance unknown.")
    boat_bus_report()
    for label, extra in (("H7 reference subset", ()), ("plus 4k7", (4700,)),
                         ("plus hypothetical 2k2", (2200,))):
        for line, down in (("SCL", ()), ("SDA", (10000,))):
            ohms, ma, high, std, fast = i2c_line_budget(H7_PULLS + extra, HOST_PULLS, down)
            print(f"  {label} {line}: {ohms:.0f} ohm, {ma:.3f} mA at LOW, "
                  f"{high:.3f} V HIGH, local 100/400 kHz ceilings {std:.1f}/{fast:.1f} pF"
                  + (" (exceeds 3 mA reference)" if ma > 3 else ""))
    print("\nRemote carrier planar gaps to SCAD placeholders")
    for name, gap in clearance_rows():
        print(f"  {name:14} {gap:.1f} mm" + (" (plan overlap or contact)" if gap == 0 else ""))
    print("\nRemote battery to power placeholders, planar only")
    for name, gap in power_zone_gaps():
        print(f"  {name:14} {gap:.1f} mm")
    issues = placement_issues()
    print("\nNominal power-zone placement:", "REVIEW" if issues else "no planar overlaps")
    for issue in issues:
        print(f"  OPEN: {issue}")
    print("\nWaveshare source gate, default unknown")
    for issue in logic_source_blockers("unknown"):
        print(f"  OPEN: {issue}")
    print("LIMIT: no contact, temperature, depth, cable or physical capacity verification.")


class ReviewTests(unittest.TestCase):
    """Check current conservation, screening and geometry failure cases."""

    def test_boat_bus_power(self):
        """Check feed domains and require the J4-J6 sum to match the rail budget."""
        parts = boat()[2]
        currents = contact_currents(parts, BOAT_PATHS)
        self.assertEqual(boat_bus_power(parts, currents),
                         [("J1.21", 5, .750), ("J3.1", 5, .100), ("J4.1", 3.3, .060),
                          ("J5.1", 3.3, .020), ("J6.1", 3.3, .020)])
        with self.assertRaisesRegex(ValueError, "sensor budget"):
            boat_bus_power(parts, {**currents, "J4.1": .080})
        with self.assertRaisesRegex(ValueError, "inventory"):
            boat_bus_power([p for p in parts if p.ref != "J3"], currents)

    def test_boat_pullup_cases(self):
        """Only documented or explicitly hypothetical 3.3 V loads enter the model."""
        pulls = {"J1": (), "J3": (), "J4": (), "J5": (), "J6": (3.3, 10000)}
        ohms, ma, _, std, fast = boat_line_budget(pulls)
        self.assertEqual(ohms, 10000)
        self.assertAlmostEqual(ma, .290)
        self.assertAlmostEqual(std, 118.0, delta=.1)
        self.assertAlmostEqual(fast, 35.4, delta=.1)
        pulls.update(dict.fromkeys(("J3", "J4", "J5"), (3.3, 2200)))
        self.assertGreater(boat_line_budget(pulls)[1], 3)

    def test_boat_unknown_pulls(self):
        """Block unknowns, 5 V pulls and a line left entirely floating."""
        empty = dict.fromkeys(("J1", "J3", "J4", "J5", "J6"), ())
        for invalid in (None, (5, 4700), (3.3, None), (3.3, 0), (3.3, math.nan), (3.3, "unknown")):
            with self.assertRaises(ValueError):
                boat_line_budget({**empty, "J3": invalid, "J6": (3.3, 10000)})
        with self.assertRaises(ValueError):
            boat_line_budget(empty)
        with self.assertRaisesRegex(ValueError, "inventory"):
            boat_line_budget({"J6": (3.3, 10000)})

    def test_i2c_segments(self):
        """Opposite-side pull-ups add sink load without changing the local RC."""
        local = i2c_line_budget(H7_PULLS)
        full = i2c_line_budget(H7_PULLS, HOST_PULLS)
        self.assertAlmostEqual(full[0], 470000 / 241)
        self.assertAlmostEqual(full[1] - local[1], 2900 / 4700)
        self.assertEqual(full[2:], local[2:])
        self.assertEqual(full[3], 400)
        self.assertAlmostEqual(full[4], 181.56, delta=0.1)
        self.assertLess(full[1], 3)
        self.assertGreater(i2c_line_budget(H7_PULLS + (2200,), HOST_PULLS)[1], 3)

    def test_adc_address_loading(self):
        """The ADDR strap reduces idle voltage and the 400 kHz load ceiling."""
        _, _, high, _, fast = i2c_line_budget(H7_PULLS, HOST_PULLS, (10000,))
        self.assertAlmostEqual(high, 3.3 * 241 / 288)
        self.assertAlmostEqual(fast, 134.5, delta=0.1)
        self.assertLess(fast, i2c_line_budget(H7_PULLS, HOST_PULLS)[4])
        with self.assertRaises(ValueError):
            i2c_line_budget((4700,), down_ohms=(10000,))

    def test_i2c_unknowns(self):
        """An unknown pull-up cannot silently become an open link."""
        for invalid in ((), (None,), (0,), (-4700,), (math.nan,), (math.inf,)):
            with self.assertRaises(ValueError):
                i2c_line_budget(invalid)
        with self.assertRaises(ValueError):
            i2c_line_budget(H7_PULLS, (None,))

    def test_contacts(self):
        b = contact_currents(boat()[2], BOAT_PATHS)
        r = contact_currents(remote()[2], REMOTE_PATHS, True)
        self.assertAlmostEqual(b["J9.1"], 1.005)
        self.assertAlmostEqual(b["J9.2"], 1.005)
        self.assertAlmostEqual(b["JP1.1"], .750)
        self.assertAlmostEqual(r["J13.1"], .955)
        self.assertAlmostEqual(r["J14.2"], .550)
        self.assertAlmostEqual(r["J1.2"], .100)

    def test_supply_and_return_faults(self):
        """Reject a missing link, swapped feed, broken return or omitted current."""
        for factory, paths, is_remote in ((boat, BOAT_PATHS, False), (remote, REMOTE_PATHS, True)):
            parts = factory()[2]
            name, sources, loads, ties = paths[-1]
            for broken in ((name, (), loads, ties), (name, sources, loads[1:], ties),
                           (name, sources, loads + loads[:1], ties)):
                with self.assertRaises(ValueError):
                    contact_currents(parts, paths[:-1] + (broken,), is_remote)
            without_link = [(n, s, l, ()) for n, s, l, _ in paths]
            with self.assertRaisesRegex(ValueError, "isolation"):
                contact_currents(parts, without_link, is_remote)
            source = "J13" if is_remote else "J9"
            swapped = [replace(p, nets=tuple(reversed(p.nets))) if p.ref == source else p for p in parts]
            with self.assertRaises(ValueError):
                contact_currents(swapped, paths, is_remote)

    def test_independent_signal_domains(self):
        """A disconnected power feed leaves data and clock paths exposed."""
        b = signal_crossings(boat()[2])
        r = signal_crossings(remote()[2], True)
        self.assertEqual(b["I2C_SDA"], {"DEVKIT_5V", "5V_MAIN", "3V3_SENSOR"})
        self.assertEqual(b["NRF_CSN"], {"DEVKIT_5V", "3V3_RF"})
        self.assertEqual(b["E22_AUX"], {"DEVKIT_5V", "5V_MAIN"})
        self.assertEqual(r["I2C_SCL"], {"H7", "3V3_LOGIC"})
        self.assertEqual(r["E22_RX"], {"5V_E22", "3V3_LOGIC"})
        self.assertEqual(r["NRF_CE"], {"3V3_RF", "3V3_LOGIC"})

    def test_rating(self):
        self.assertEqual(family_rating("Connector_JST:JST_ZH_B4B")[1][0], 1)
        self.assertEqual(screen_contact(.8, 1), "within reference")
        self.assertEqual(screen_contact(.81, 1), "above reference")
        self.assertEqual(screen_contact(.1, None), "unrated")
        with self.assertRaises(ValueError):
            screen_contact(-1, 1)

    def test_source_gate(self):
        self.assertEqual(len(logic_source_blockers("unknown")), 3)
        self.assertTrue(logic_source_blockers("5V", 1, True))
        self.assertTrue(logic_source_blockers("3V3", .12, True))
        self.assertTrue(logic_source_blockers("3V3", float("nan"), True))
        self.assertFalse(logic_source_blockers("3V3", .125, True))

    def test_envelopes(self):
        gaps = dict(clearance_rows())
        self.assertAlmostEqual(gaps["battery"], 5.5)
        self.assertAlmostEqual(gaps["distribution"], math.hypot(3.5, 9.5))
        self.assertAlmostEqual(dict(power_zone_gaps())["converter"], 11.5)
        self.assertEqual(placement_issues(), [])
        old = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
        old["distribution"] = Zone("distribution", 0, -35, 30, 12)
        self.assertTrue(any("carrier" in issue.lower() for issue in placement_issues(old)))
        with self.assertRaises(ValueError):
            power_envelopes("")

    def test_invalid_pin(self):
        with self.assertRaises(ValueError):
            pin_net(boat()[2], "J1.1")


def main():
    """Run the portable review or its fault-focused tests."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true")
    args = parser.parse_args()
    if args.test:
        unittest.main(argv=[__file__])
    else:
        report()


if __name__ == "__main__":
    main()

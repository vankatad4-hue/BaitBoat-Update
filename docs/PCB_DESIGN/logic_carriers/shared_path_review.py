"""Estimate shared trace drops and enclosure heat sensitivity for review.

Run with KiCad Python for actual routed paths. The trace-only shortest-path
model ignores the GND pour, parallel current sharing, contacts and module copper.
The separate J9 study adds trial external losses to the DevKit paths.
These are routing diagnostics, not circuit solutions or thermal qualification.
"""
import argparse
from collections import defaultdict
from dataclasses import dataclass
import heapq
import math
from pathlib import Path
import unittest

from power_budget import (BOAT, REMOTE, COPPER_RESISTIVITY, COPPER_TEMP_COEFFICIENT,
                          BREAKER_STRESS_V, EFFICIENCY, HEADROOM, TPS259474_OHM, switch_window,
                          tps259474_window, trace_resistance)

HERE = Path(__file__).resolve().parent
COPPER_UM = 35.0
TEMPERATURE_C = 60.0
BOARD_MM = 1.6
VIA_DRILL_MM = 0.4
VIA_PLATING_UM = 25.0

# Each tuple identifies a source pin and the simultaneous load pins in amperes.
# The DevKit ground is assigned to one pin to expose a possible shared return.
BOAT_PATHS = (
    ("5V_MAIN + DEVKIT_5V", ("J9.1",), (("J1.21", .750), ("J3.1", .100), ("J8.1", .155)), (("JP1.1", "JP1.2"),)),
    ("3V3_RF", ("J10.1",), (("J7.1", .250),), ()),
    ("3V3_SENSOR", ("J11.1",), (("J4.1", .060), ("J5.1", .020), ("J6.1", .020)), ()),
    ("GND", ("J9.2", "J10.2", "J11.2"), (("J1.22", .750), ("J3.2", .100), ("J8.2", .155),
                                         ("J7.2", .250), ("J4.2", .060), ("J5.2", .020), ("J6.2", .020)), ()),
)
REMOTE_PATHS = (
    ("SYS_5V", ("J13.2",), (("J14.1", .550),), ()),
    ("5V_E22", ("J13.4",), (("J12.1", .155),), ()),
    ("3V3_RF", ("J13.3",), (("J9.1", .250),), ()),
    ("3V3_LOGIC", ("J1.1",), (("J2.1", .020), ("J3.1", .020), ("J6.1", .010),
                              ("J7.1", .010), ("J8.1", .010), ("J10.1", .015), ("J11.1", .015)), ()),
    ("GND", ("J13.1",), (("J14.2", .450), ("J12.2", .155), ("J9.2", .250),
                          ("J2.2", .020), ("J3.2", .020), ("J6.2", .010), ("J7.2", .010),
                          ("J8.2", .010), ("J10.2", .015), ("J11.2", .015)), (("J1.2", "J14.2"),)),
)


def via_resistance():
    """Estimate a full through-via barrel resistance at the assumed temperature."""
    area = math.pi * VIA_DRILL_MM * 1e-3 * VIA_PLATING_UM * 1e-6
    rho = COPPER_RESISTIVITY * (1 + COPPER_TEMP_COEFFICIENT * (TEMPERATURE_C - 20))
    return rho * BOARD_MM * 1e-3 / area


def j9_breaker_window(ilm_ohm=2100):
    """Screen a distinct downstream TPS259474L against reserved load and source.

    TI SLVSFC9C equation 5, ±10% above 1 A and a 1% setting resistor.
    This is a timed breaker. Its trip setting cannot bound fault current.
    """
    rail = BOAT[0]
    low, high = tps259474_window(ilm_ohm)
    if low <= rail.amps * HEADROOM or rail.candidate_amps is None or high > rail.candidate_amps:
        raise ValueError("J9 breaker window outside planning margins")
    return low, high


@dataclass(frozen=True)
class J9Case:
    """Voltage losses in V at the planning load, with a separate fixed allowance."""
    name: str
    switch_v: float
    wiring_v: float
    pcb_v: float
    fixed_v: float

    def drop(self, scale=1.0):
        """Stress all simultaneous currents together without scaling fixed losses."""
        if not math.isfinite(scale) or scale <= 0:
            raise ValueError("Invalid J9 load scale")
        return (self.switch_v + self.wiring_v + self.pcb_v) * scale + self.fixed_v


def j9_cases(feed_v, return_v, wire_mm=100, shared_mohm=40, branch_mohm=20):
    """Compare two protection options on the same J1.21 and J1.22 copper.

    A 22 AWG equivalent round trip covers both tails. The shared contact
    allowance covers both poles of J9 and the service pair. Only the DevKit
    current crosses the second allowance for JP1 and socket connections.
    """
    if any(not math.isfinite(x) or x <= 0 for x in (feed_v, return_v, wire_mm, shared_mohm, branch_mohm)):
        raise ValueError("J9 requires positive path, wire and contact assumptions")
    rail = BOAT[0]
    _, sources, loads, links = BOAT_PATHS[0]
    if (rail.feed != "J9.1" or rail.ground != "J9.2" or rail.volts != 5
            or sources != (rail.feed,) or links != (("JP1.1", "JP1.2"),)
            or not math.isclose(sum(a for _, a in loads), rail.amps)):
        raise ValueError("Review J9 feed, loads and isolation before projecting margins")
    devkit = dict(loads)["J1.21"]
    rho = COPPER_RESISTIVITY * (1 + COPPER_TEMP_COEFFICIENT * (TEMPERATURE_C - 20))
    wire_ohm = rho * 2 * wire_mm * 1e-3 / (.326e-6)
    wiring = rail.amps * (wire_ohm + shared_mohm / 1000) + devkit * branch_mohm / 1000
    # 45 mOhm is characterized at 3 A. Add a separate 17 mV sensitivity
    # allowance for the low-load ideal-diode regime, not a specified bound.
    breaker_v = rail.amps * TPS259474_OHM
    return (J9Case("TPS2553-1, routed", rail.amps * .135, wiring, feed_v + return_v, 0),
            J9Case("TPS259474L, routed", breaker_v, wiring, feed_v + return_v, BREAKER_STRESS_V))


def report_j9(drops):
    """Show positive and negative margins without claiming a safe input range."""
    rail = BOAT[0]
    # Alternate TSR 2-2450 sensitivity: set, line, load and 35 K drift.
    spread = rail.volts * (.02 + .005 + .01 + .0002 * 35)
    print("\nJ9 HOLD: external protection options, no physical acceptance")
    for label, (lo, hi) in (("TPS2553-1", switch_window(rail)), ("TPS259474L", j9_breaker_window())):
        print(f"  {label} {lo:.4f}-{hi:.4f} A, above reserved load by "
              f"{(lo-rail.amps*HEADROOM)*1000:.1f} mA at low trip")
    print(f"  TSR 2-2450 static study {rail.volts-spread:.3f}-{rail.volts+spread:.3f} V, "
          "4.75 V pin target is illustrative only")
    for case in j9_cases(drops["J1.21"], drops["J1.22"]):
        print(f"  {case.name}: protection {(case.switch_v+case.fixed_v)*1000:.1f} mV, "
              f"wire + contacts {case.wiring_v*1000:.1f} mV, PCB {case.pcb_v*1000:.1f} mV, "
              f"pin {rail.volts-case.drop():.3f} V nominal, "
              f"{rail.volts-case.drop(HEADROOM):.3f} V nominal with reserve, "
              f"{rail.volts-spread-case.drop(HEADROOM):.3f} V low source with reserve, "
              f"needs {4.75+case.drop(HEADROOM):.3f} V at source for target with reserve")


def thermal_rise(watts, resistance_k_per_w):
    """Return steady-state lumped temperature rise for an assumed resistance."""
    if watts < 0 or resistance_k_per_w <= 0:
        raise ValueError("Invalid thermal inputs")
    return watts * resistance_k_per_w


def enclosure_watts(rails):
    """Conservative heat input if all electrical input becomes local heat."""
    return sum(rail.watts for rail in rails) / EFFICIENCY


def shell_resistance(area_m2, fraction, inner_h, outer_h, wall_m=.00325, conductivity=.2):
    """Estimate series convection and wall resistance for an assumed active area."""
    if min(area_m2, fraction, inner_h, outer_h, wall_m, conductivity) <= 0 or fraction > 1:
        raise ValueError("Invalid shell assumptions")
    active = area_m2 * fraction
    return (1/inner_h + wall_m/conductivity + 1/outer_h) / active


def remote_box_area():
    """Read the nominal SCAD envelope and approximate it as a rectangular box."""
    from remote_stack_audit import scad_parameters
    params, _ = scad_parameters()
    w, h = params["W"]/1000, params["H"]/1000
    d = (params["front_th"] + params["rear_h"])/1000
    return 2*(w*h + w*d + h*d)


def projection(point, a, b):
    """Return the closest point on a segment and its fractional position."""
    dx, dy = b[0]-a[0], b[1]-a[1]
    den = dx*dx + dy*dy
    t = max(0, min(1, ((point[0]-a[0])*dx + (point[1]-a[1])*dy)/den)) if den else 0
    return (round(a[0]+t*dx), round(a[1]+t*dy)), t


def intersection(a, b, c, d):
    """Return the centerline crossing of two segments, if present."""
    rx, ry, sx, sy = b[0]-a[0], b[1]-a[1], d[0]-c[0], d[1]-c[1]
    den = rx*sy - ry*sx
    if not den:
        return None  # Collinear endpoints are handled by projection.
    qx, qy = c[0]-a[0], c[1]-a[1]
    t, u = (qx*sy-qy*sx)/den, (qx*ry-qy*rx)/den
    if 0 <= t <= 1 and 0 <= u <= 1:
        return (round(a[0]+t*rx), round(a[1]+t*ry))
    return None


class RouteGraph:
    """An undirected resistance graph with explicit shared copper edges."""
    def __init__(self):
        self.adj = defaultdict(list)
        self.edges = []

    def add(self, a, b, resistance, label):
        """Add an edge and retain its description for the current report."""
        if a == b:
            return
        index = len(self.edges)
        self.edges.append((resistance, label))
        self.adj[a].append((b, resistance, index))
        self.adj[b].append((a, resistance, index))

    def paths(self, sources, loads):
        """Assign each load to one lowest-resistance path and sum shared currents."""
        dist, parent, queue = {}, {}, []
        for source in sources:
            dist[source] = 0
            heapq.heappush(queue, (0, source))
        while queue:
            cost, node = heapq.heappop(queue)
            if cost != dist[node]:
                continue
            for other, resistance, edge in self.adj[node]:
                candidate = cost + resistance
                if candidate < dist.get(other, math.inf):
                    dist[other] = candidate
                    parent[other] = (node, edge)
                    heapq.heappush(queue, (candidate, other))
        current = defaultdict(float)
        routes = []
        for node, amps in loads:
            if node not in dist:
                raise ValueError(f"No trace-only route to {node}")
            path = []
            while node in parent:
                node, edge = parent[node]
                path.append(edge)
                current[edge] += amps
            routes.append(path)
        drops = [sum(self.edges[e][0]*current[e] for e in path) for path in routes]
        return drops, current


def board_graph(board, nets, ties):
    """Build a graph from KiCad centerlines, pad contacts and through vias."""
    import pcbnew as pcb
    thickness = pcb.ToMM(board.GetDesignSettings().GetBoardThickness())
    if abs(thickness - BOARD_MM) > .001:
        raise ValueError(f"Update via model for {thickness:.3f} mm board thickness")
    layers = (pcb.F_Cu, pcb.In1_Cu, pcb.In2_Cu, pcb.B_Cu)
    layer_index = {layer: i for i, layer in enumerate(layers)}
    graph, pins, tracks, vias = RouteGraph(), {}, [], []
    def pos(v):
        """Keep KiCad integer coordinates to match coincident junctions."""
        return (v.x, v.y)
    for fp in board.GetFootprints():
        for pad in fp.Pads():
            if pad.GetNetname().lstrip("/") not in nets:
                continue
            xy = pos(pad.GetPosition())
            on = [i for i, layer in enumerate(layers) if pad.IsOnLayer(layer)]
            if not on:
                continue
            nodes = [(i, *xy) for i in on]
            pins[f"{fp.GetReference()}.{pad.GetNumber()}"] = nodes[0]
            for n in nodes[1:]:
                graph.add(nodes[0], n, 0, "pad")
            vias.append((xy, on, pad, 0))
    for item in board.GetTracks():
        if item.GetNetname().lstrip("/") not in nets:
            continue
        if isinstance(item, pcb.PCB_VIA):
            if abs(pcb.ToMM(item.GetDrill()) - VIA_DRILL_MM) > .001:
                raise ValueError("Update via model for the selected drill diameter")
            xy = pos(item.GetPosition())
            for i in range(3):
                graph.add((i, *xy), (i+1, *xy), via_resistance()/3, "via barrel")
            vias.append((xy, list(range(4)), None, item.GetWidth(pcb.F_Cu)/2))
        else:
            a, b = pos(item.GetStart()), pos(item.GetEnd())
            tracks.append((layer_index[item.GetLayer()], a, b, pcb.ToMM(item.GetWidth())))
    cuts = [{a, b} for _, a, b, _ in tracks]
    for i, (layer, a, b, width) in enumerate(tracks):
        for j in range(i):
            other, c, d, _ = tracks[j]
            if layer != other:
                continue
            cross = intersection(a, b, c, d)
            if cross is not None:
                cuts[i].add(cross)
                cuts[j].add(cross)
            else:
                for point in (c, d):
                    near, _ = projection(point, a, b)
                    if math.dist(point, near) <= 1:
                        cuts[i].add(near)
                for point in (a, b):
                    near, _ = projection(point, c, d)
                    if math.dist(point, near) <= 1:
                        cuts[j].add(near)
        for xy, on, pad, radius in vias:
            if layer not in on:
                continue
            near, _ = projection(xy, a, b)
            hit = pad.HitTest(pcb.VECTOR2I(*near)) if pad else math.dist(xy, near) <= radius
            if hit:
                cuts[i].add(near)
                graph.add((layer, *xy), (layer, *near), 0, "pad contact")
    for (layer, a, b, width), points in zip(tracks, cuts):
        ordered = sorted(points, key=lambda x: projection(x, a, b)[1])
        for start, end in zip(ordered, ordered[1:]):
            length = math.dist(start, end)/1e6
            if length > 0:
                resistance = trace_resistance(width, length, COPPER_UM, TEMPERATURE_C)
                graph.add((layer, *start), (layer, *end), resistance,
                          f"L{layer+1} {width:.2f} mm x {length:.2f} mm "
                          f"near ({start[0]/1e6:.2f}, {start[1]/1e6:.2f}) mm")
    for a, b in ties:
        graph.add(pins[a], pins[b], 0, "external ideal link")
    return graph, pins


def check_open_jumper(graph, pins):
    """Require two distinct connected islands before modelling the fitted shunt."""
    pending = [pins["J9.1"]]
    visited = set()
    while pending:
        node = pending.pop()
        if node not in visited:
            visited.add(node)
            pending.extend(other for other, _, _ in graph.adj[node])
    for pin in ("JP1.1", "J3.1", "J8.1", "TP2.1"):
        if pins[pin] not in visited:
            raise ValueError(f"Open JP1 also disconnected {pin} from J9")
    if pins["JP1.2"] in visited or pins["J1.21"] in visited:
        raise ValueError("J9 bypasses open JP1")
    graph.paths([pins["JP1.2"]], [(pins["J1.21"], .75)])


def verify_boat_feed(board):
    """Compare the reviewed pads and via-free branch with actual KiCad copper."""
    import pcbnew as pcb
    from power_routing import boat_feed_routes
    grouped = {"5V_MAIN": [], "DEVKIT_5V": []}
    for fp in board.GetFootprints():
        for pad in fp.Pads():
            net = pad.GetNetname().lstrip("/")
            if net in grouped:
                pos = pad.GetPosition()
                grouped[net].append(dict(ref=f"{fp.GetReference()}.{pad.GetNumber()}",
                                         x=pcb.ToMM(pos.x), y=pcb.ToMM(pos.y)))
    routes, _ = boat_feed_routes(grouped)
    expected = [(a, b, c, d, w) for net, _, a, b, c, d, w in routes if net == "DEVKIT_5V"]
    actual = []
    for track in board.GetTracks():
        if track.GetNetname().lstrip("/") != "DEVKIT_5V":
            continue
        if isinstance(track, pcb.PCB_VIA) or track.GetLayer() != pcb.B_Cu:
            raise ValueError("DevKit branch changed layers")
        a, b = track.GetStart(), track.GetEnd()
        actual.append(tuple(round(pcb.ToMM(v), 6) for v in (a.x, a.y, b.x, b.y, track.GetWidth())))
    if sorted(actual) != sorted(expected):
        raise ValueError("Review isolated DevKit copper against the generator")
    check_open_jumper(*board_graph(board, set(grouped), ()))
    length = sum(math.hypot(c-a, d-b) for a, b, c, d, _ in actual)
    print(f"  Open JP1 isolates DevKit 5 V, rear branch {length:.2f} mm, no vias")


def review_board(key, plans):
    """Print per-load trace-only drops and the most dissipative shared edges."""
    path = HERE / key / f"{key.title()}_Logic_Carrier.kicad_pcb"
    print(f"\n{key.upper()} trace-only paths at {TEMPERATURE_C:.0f} C")
    import pcbnew as pcb
    board = pcb.LoadBoard(str(path))
    if key == "boat":
        verify_boat_feed(board)
    pin_nets = {f"{fp.GetReference()}.{pad.GetNumber()}": pad.GetNetname().lstrip("/")
                for fp in board.GetFootprints() for pad in fp.Pads()}
    pin_drops = {}
    for name, sources, loads, ties in plans:
        # Include only nets belonging to the source, loads and explicit jumper.
        nets = {pin_nets[p] for p in sources + tuple(p for p, _ in loads)}
        nets.update(pin_nets[p] for tie in ties for p in tie)
        graph, pins = board_graph(board, nets, ties)
        drops, current = graph.paths([pins[p] for p in sources], [(pins[p], a) for p, a in loads])
        print(f"  {name}")
        for (pin, amps), drop in zip(loads, drops):
            pin_drops[pin] = drop
            print(f"    {pin}: {amps:.3f} A, assigned path drop {drop*1000:.1f} mV")
        ranked = sorted(current, key=lambda e: graph.edges[e][0]*current[e]**2, reverse=True)
        for e in ranked[:3]:
            resistance, label = graph.edges[e]
            if resistance:
                print(f"    shared loss {resistance*current[e]**2*1000:.2f} mW at {current[e]:.3f} A, {label}")
    if key == "boat":
        report_j9(pin_drops)


def report_thermal():
    """Print a sensitivity sweep using hypothetical enclosure resistances."""
    for name, rails in (("Boat", BOAT), ("Remote", REMOTE)):
        watts = enclosure_watts(rails)
        print(f"\n{name}: {watts:.3f} W upper planning heat if all logic input dissipates inside")
        for theta in (5, 10, 20):
            print(f"  assumed {theta} K/W gives {thermal_rise(watts, theta):.1f} K rise")
    area = remote_box_area()
    print(f"\nRemote SCAD bounding-box area approximation {area:.3f} m²")
    for label, fraction, inner_h, outer_h in (("restricted", .25, 2, 5), ("middle", .50, 5, 8), ("favorable", 1, 8, 12)):
        theta = shell_resistance(area, fraction, inner_h, outer_h)
        print(f"  {label}: {theta:.2f} K/W, {thermal_rise(enclosure_watts(REMOTE), theta):.1f} K rise")
    print("Assumed enclosure resistances are illustrative. No material or temperature was measured.")


class ModelTests(unittest.TestCase):
    """Check shared-edge accounting, geometry and thermal arithmetic."""
    def test_j9_breaker(self):
        """Check adverse setting corners against the budget and converter."""
        low, high = j9_breaker_window()
        self.assertAlmostEqual(low, 1.41471, places=5)
        self.assertAlmostEqual(high, 1.76402, places=5)
        self.assertGreater(low - BOAT[0].amps * HEADROOM, .15)
        self.assertLess(high, BOAT[0].candidate_amps)
        for value in (0, math.nan, 1600, 2400):
            with self.assertRaises(ValueError):
                j9_breaker_window(value)

    def test_j9_layout_comparison(self):
        """Use rounded historical drops as a fixture independent of KiCad."""
        old = j9_cases(.1169, .0382)[0]
        revised, pair = j9_cases(.0202, .0382)
        self.assertAlmostEqual(old.drop() - revised.drop(), .0967)
        self.assertAlmostEqual(revised.drop() - pair.drop(), .07345)
        self.assertAlmostEqual(5 - pair.drop(), 4.812, places=3)
        self.assertGreater(5 - pair.drop(HEADROOM), 4.75)
        self.assertLess(4.79 - pair.drop(HEADROOM), 4.75)
        self.assertAlmostEqual(pair.drop(HEADROOM) - pair.fixed_v,
                               (pair.drop() - pair.fixed_v) * HEADROOM)

    def test_feed_geometry(self):
        """Keep the routed jumper coordinates in sync with the portable model."""
        from carrier_model import boat
        from power_routing import boat_feed_routes
        parts = {p.ref: p for p in boat()[2]}
        jumper = parts["JP1"]
        self.assertEqual((jumper.angle, jumper.nets), (-90, ("5V_MAIN", "DEVKIT_5V")))
        groups = defaultdict(list)
        for ref in ("J9", "J3", "J8", "TP2", "JP1"):
            part = parts[ref]
            groups[part.nets[0]].append(dict(ref=f"{ref}.1", x=part.x, y=part.y))
        groups["DEVKIT_5V"] = [dict(ref="JP1.2", x=jumper.x-2.54, y=jumper.y),
                               dict(ref="J1.21", x=parts["J1"].x-20*2.54, y=parts["J1"].y)]
        routes, vias = boat_feed_routes(groups)
        rear = [r for r in routes if r[0] == "DEVKIT_5V"]
        self.assertEqual(vias, [("5V_MAIN", 10, 50)])
        self.assertEqual(rear[0][2:4], (7.46, 64.25))
        self.assertEqual(rear[-1][4:6], (15.67, 5.57))
        self.assertTrue(all(a[4:6] == b[2:4] for a, b in zip(rear, rear[1:])))
        self.assertTrue(all(r[1] == 3 and r[-1] >= 1.5 for r in rear))
        groups["DEVKIT_5V"][0]["x"] += .25
        with self.assertRaises(ValueError):
            boat_feed_routes(groups)

    def test_open_jumper(self):
        """A missing tee, severed DevKit feed or permanent bypass must fail."""
        pins = {name: i for i, name in enumerate(("J9.1", "JP1.1", "J3.1", "J8.1", "TP2.1",
                                                "JP1.2", "J1.21"))}
        graph = RouteGraph()
        for i in range(1, 5):
            graph.add(0, i, .01, "main")
        with self.assertRaises(ValueError):
            check_open_jumper(graph, pins)
        graph.add(5, 6, .02, "isolated")
        check_open_jumper(graph, pins)
        with self.assertRaises(ValueError):
            check_open_jumper(graph, {**pins, "TP2.1": 7})
        graph.add(1, 5, 0, "bypass")
        with self.assertRaises(ValueError):
            check_open_jumper(graph, pins)

    def test_j9_contact_currents(self):
        """The harness sees the whole rail, but JP1 sees only the DevKit."""
        def loss(**options):
            """Evaluate one fixture with a changed external path."""
            return j9_cases(.1484, .0599, **options)[0].wiring_v
        self.assertAlmostEqual(loss(shared_mohm=50) - loss(), .01005)
        self.assertAlmostEqual(loss(branch_mohm=30) - loss(), .00750)
        self.assertAlmostEqual(loss(wire_mm=200) - loss(), .01230, places=5)
        for options in (dict(wire_mm=-1), dict(shared_mohm=math.inf), dict(branch_mohm=0)):
            with self.assertRaises(ValueError):
                loss(**options)
        with self.assertRaises(ValueError):
            j9_cases(math.nan, .0599)
        with self.assertRaises(ValueError):
            j9_cases(.1484, .0599)[0].drop(-.1)

    def test_shared_path(self):
        g = RouteGraph()
        g.add(0, 1, .1, "shared")
        g.add(1, 2, .2, "branch")
        g.add(1, 3, .3, "branch")
        drops, currents = g.paths([0], [(2, 1), (3, 2)])
        self.assertAlmostEqual(currents[0], 3)
        self.assertAlmostEqual(drops[0], .5)
        self.assertAlmostEqual(drops[1], .9)

    def test_geometry(self):
        self.assertEqual(intersection((0, 0), (4, 4), (0, 4), (4, 0)), (2, 2))
        self.assertIsNone(intersection((0, 0), (4, 0), (0, 1), (4, 1)))
        self.assertEqual(projection((2, 3), (0, 0), (4, 0))[0], (2, 0))

    def test_heat(self):
        self.assertAlmostEqual(enclosure_watts(REMOTE), 4.35/.85)
        self.assertEqual(thermal_rise(2, 10), 20)
        self.assertGreater(via_resistance(), 0)
        with self.assertRaises(ValueError):
            thermal_rise(2, 0)
        self.assertAlmostEqual(shell_resistance(1, 1, 2, 4, .002, .2), .76)
        self.assertGreater(shell_resistance(1, .5, 2, 4), shell_resistance(1, 1, 2, 4))
        self.assertGreater(remote_box_area(), 0)
        with self.assertRaises(ValueError):
            shell_resistance(1, 2, 2, 4)

    def test_load_totals(self):
        self.assertAlmostEqual(sum(a for _, a in BOAT_PATHS[-1][2]), sum(r.amps for r in BOAT))
        self.assertAlmostEqual(sum(a for _, a in REMOTE_PATHS[-1][2]), .55 + .155 + .25)

    def test_pin_contracts(self):
        """Reject stale connector references when the carrier model changes."""
        from carrier_model import boat, remote
        from power_routing import PRIORITY
        from rf_layout_audit import POWER_NETS
        self.assertEqual(set(PRIORITY), POWER_NETS)
        for factory, plans in ((boat, BOAT_PATHS), (remote, REMOTE_PATHS)):
            pins = {f"{part.ref}.{i}": net for part in factory()[2]
                    for i, net in enumerate(part.nets, 1)}
            for name, sources, loads, ties in plans:
                refs = sources + tuple(pin for pin, _ in loads) + tuple(pin for tie in ties for pin in tie)
                self.assertTrue(all(pins.get(pin) for pin in refs), name)
                allowed = {"5V_MAIN", "DEVKIT_5V"} if name.startswith("5V_MAIN") else {name}
                self.assertTrue({pins[pin] for pin in refs} <= allowed, name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="Run portable model tests")
    parser.add_argument("--thermal-only", action="store_true", help="Skip KiCad path analysis")
    args = parser.parse_args()
    if args.test:
        unittest.main(argv=[__file__])
    else:
        report_thermal()
        if not args.thermal_only:
            review_board("boat", BOAT_PATHS)
            review_board("remote", REMOTE_PATHS)

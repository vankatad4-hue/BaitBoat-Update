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


# Alternate external source study only. No change to the installed harness,
# default rail budgets, manufacturing drawings or permissions to power J1/J14.
USB_VBUS_A = 1.500  # Advertisement for both candidates. VCONN is separate.
USB_SOURCE_A = USB_VBUS_A + .010  # Assumed auxiliary load.
USB_BOOST_V = 5.14
USB_ERROR = .02  # Target total regulation error including ripple.
TPS259474_OHM = .045  # TPS259474L maximum specified at 3 A.
BREAKER_STRESS_V = .017  # Rounded 10 mA figure, a stress case only at higher loads.
USB_SWITCH_OHM = .098  # TPS25821 maximum specified at 1.5 A.
USB_PORT_MIN = 4.75  # Also a trial target at the sink, whose limits need verification.
USB_PORT_MAX = 5.50
BOOST_INPUT_MIN = 2.7  # TPS61088 specified input range starts here.
ADAPTER_A = .020  # Planning allowance on each side of an ISO1640.
ALT_LOGIC = Rail("3V3_LOGIC", 3.3, "J1.1", "J13.1", 133,
                 (replace(REMOTE[0].loads[1], basis="separate regulator hypothesis"),
                  Load("I2C interface", ADAPTER_A, "assumed")))
ALT_CARRIER = (*REMOTE[1:], ALT_LOGIC)  # J13.2 open. No 5 V display load here.


def usb_source_voltage(local_ohm=.015, cable_ohm=.025, route_drop=0, extra_v=0):
    """Return low-corner VBUS at source and cable end at the full advertisement.

    Cable resistance is a round-trip design target including contacts. The
    optional route drop adds the carrier trace estimate to the local path.
    extra_v tests an additional unbudgeted loss, separate from that estimate.
    """
    if not all(math.isfinite(x) and x >= 0 for x in (local_ohm, cable_ohm, route_drop, extra_v)):
        raise ValueError("Invalid USB path loss")
    port = (USB_BOOST_V * (1 - USB_ERROR) - USB_SOURCE_A * (TPS259474_OHM + local_ohm)
            - USB_VBUS_A * USB_SWITCH_OHM - route_drop - extra_v)
    return port, port - USB_VBUS_A * cable_ohm


def divider_window(top, tolerance, vmin, vmax):
    """Bound a 10 kΩ bottom divider with independent errors and ±0.1 µA leakage."""
    if not 0 <= tolerance < 1:
        raise ValueError("Invalid divider tolerance")
    lo, hi = top * (1-tolerance), top * (1+tolerance)
    return (vmin * (1 + lo / (10000 * (1+tolerance))) - lo * .1e-6,
            vmax * (1 + hi / (10000 * (1-tolerance))) + hi * .1e-6)


def usb_ovlo_window(tolerance=.001):
    """Screen a dedicated TPS259474L two-resistor OVLO divider at the boost output.

    Excludes turnoff delay, overshoot, external leakage and dynamic ground shifts.
    """
    return (divider_window(34600, tolerance, 1.183, 1.223),
            divider_window(34600, tolerance, 1.076, 1.116))


def j14_trace_drop():
    """Estimate the extra losses if the dedicated source were routed via J14.

    The alternative logic regulator returns via J13.1. Remove the baseline
    external H7 ground tie and assign the carrier-side adapter draw to J1.2.
    Only this optional comparison requires the KiCad Python environment.
    """
    import pcbnew as pcb
    from shared_path_review import HERE, REMOTE_PATHS, board_graph
    board = pcb.LoadBoard(str(HERE / "remote/Remote_Logic_Carrier.kicad_pcb"))
    gnd = next(loads for name, _, loads, _ in REMOTE_PATHS if name == "GND")
    other = [(pin, amps * HEADROOM) for pin, amps in gnd if pin != "J14.2"]
    other.append(("J1.2", ADAPTER_A * HEADROOM))
    if not math.isclose(sum(a for _, a in other), sum(r.amps for r in ALT_CARRIER) * HEADROOM):
        raise ValueError("Check alternate J13.1 return loads")
    drops = []
    for net, source, load in (("SYS_5V", "J13.2", "J14.1"), ("GND", "J13.1", "J14.2")):
        graph, pins = board_graph(board, {net}, ())
        loads = [(pins[load], USB_SOURCE_A)]
        if net == "GND":
            loads.extend((pins[pin], amps) for pin, amps in other)
        drops.append(graph.paths([pins[source]], loads)[0][0])
    return drops


def usb_pack_branch(bus_v, watts, loop_ohm=.010, efficiency=EFFICIENCY):
    """Solve I*(Vbus - I*R) = Pout/efficiency for the low-current operating point.

    Vbus is the loaded distribution voltage after the pack disconnect. Each
    branch has a separate input breaker. No pack sag or cutoff is inferred.
    """
    if (not all(math.isfinite(x) for x in (bus_v, watts, loop_ohm, efficiency))
            or min(bus_v, watts) <= 0 or loop_ohm < 0 or not 0 < efficiency <= 1):
        raise ValueError("Invalid loaded supply case")
    power = watts / efficiency
    discriminant = bus_v**2 - 4 * (TPS259474_OHM + loop_ohm) * power
    if discriminant <= 0:
        raise ValueError("No stable constant-power operating point in this model")
    converter_v = (bus_v + math.sqrt(discriminant)) / 2
    return converter_v, power / converter_v


def tps259474_window(ohms):
    """Estimate TPS259474L threshold corners with 1% RILM and 10% device error."""
    setting = 3334 / ohms if ohms > 0 else 0
    if not 1 < setting / 1.01 <= setting / .99 <= 6:
        raise ValueError("Outside modeled TPS259474L current range")
    return setting * .90 / 1.01, setting * 1.10 / .99


def usb_cable_study(*, cable_ohm=.075, local_ohm=.015, tolerance=.001,
                    regulation_v=.025, overshoot_v=.020, efficiency=EFFICIENCY,
                    sag_v=.050, load_uf=180, slew_v_ms=1.2):
    """Evaluate the TUSB321AI and switched TPS259474L option at adverse corners.

    Positive margins qualify only the arithmetic. The controller and VCONN
    draw come from a second boost on the carrier *input* branch, off J13.
    """
    assumptions = (cable_ohm, local_ohm, tolerance, regulation_v, overshoot_v,
                   efficiency, sag_v, load_uf, slew_v_ms)
    if (not all(math.isfinite(x) and x >= 0 for x in assumptions)
            or min(cable_ohm, local_ohm, load_uf, slew_v_ms) <= 0):
        raise ValueError("Invalid USB-C candidate assumptions")
    lo, hi = divider_window(32500, tolerance, 1.186, 1.222)
    lo, hi = lo-regulation_v, hi+regulation_v
    ov, _ = usb_ovlo_window(tolerance)
    uv_on = divider_window(18500, tolerance, 1.183, 1.223)
    uv_off = divider_window(18500, tolerance, 1.076, 1.116)
    port = lo - USB_SOURCE_A * local_ohm - USB_VBUS_A * TPS259474_OHM - BREAKER_STRESS_V
    sink = port - USB_VBUS_A * cable_ohm
    # Allow for the entire specified VCONN overcurrent corner, not just
    # the expected unmarked cable. Controller and supervisor loads are trial values.
    control_a = .375 + .010
    controller_v = lo - control_a * (local_ohm + TPS259474_OHM) - BREAKER_STRESS_V
    usb_w = USB_SOURCE_A * HEADROOM * hi
    other_w = (sum(r.watts for r in ALT_CARRIER) + hi * control_a) * HEADROOM
    # Bracket a normal loaded bus and a late brownout trip with additional sag.
    def branch(bus, watts):
        """Include a separate breaker stress allowance on each input path."""
        return usb_pack_branch(bus-BREAKER_STRESS_V, watts, efficiency=efficiency)
    brownout = uv_off[0]-sag_v
    boost, usb_a = branch(brownout, usb_w)
    auxiliary, other_a = branch(brownout, other_w)
    normal_a = sum(branch(3.3, w)[1] for w in (usb_w, other_w))
    # Separate the sink's startup surge from the steady output reserve.
    inrush = load_uf * slew_v_ms / 1000
    # A switched bleed at 330 ohms +5%, starting at the protection ceiling.
    discharge_ms = 330 * 1.05 * load_uf / 1000 * math.log(USB_PORT_MAX/.5)
    margins = {
        "source floor": port - USB_PORT_MIN,
        "display floor": sink - USB_PORT_MIN,
        "controller supply": controller_v - 4.5,
        "OVLO nuisance": ov[0] - hi,
        "cutoff peak": USB_PORT_MAX - ov[1] - overshoot_v,
        "start": 3.55 - uv_on[1],
        "run": 3.3 - uv_off[1],
        "boost minimum": min(boost, auxiliary) - BOOST_INPUT_MIN,
        "USB input trip": tps259474_window(680)[0] - usb_a,
        "aux input trip": tps259474_window(1240)[0] - other_a,
        "VBUS trip": tps259474_window(1500)[0] - USB_VBUS_A * HEADROOM,
        "controller trip": tps259474_window(2740)[0] - control_a * HEADROOM,
        "attach surge": USB_SOURCE_A * HEADROOM - USB_SOURCE_A - inrush,
        "bleed time": 200 - discharge_ms,
    }
    # Enforce the hot harness limit even when nominal voltage still has margin.
    misses = tuple(name for name, margin in margins.items() if margin <= 0)
    if cable_ohm > .075:
        misses += ("cable limit",)
    return dict(port=port, sink=sink, controller=controller_v, low=lo, high=hi, normal_a=normal_a,
                brownout=brownout, brownout_a=usb_a+other_a, boost=boost,
                discharge_ms=discharge_ms, inrush=inrush, margins=margins, misses=misses)


def report_usb_cable_study():
    """Report nominal design assumptions and sensitivity failures, never a release."""
    print("Remote TUSB321AI candidate HOLD, independent VBUS breaker and controller supply")
    for label, inputs in (("design", {}), ("long loop", dict(cable_ohm=.110)),
                          ("divider", dict(tolerance=.01)), ("ripple", dict(regulation_v=.065)),
                          ("overshoot", dict(overshoot_v=.040)), ("sag", dict(sag_v=.150)),
                          ("efficiency", dict(efficiency=.75)), ("capacitive load", dict(load_uf=330))):
        s = usb_cable_study(**inputs)
        print(f"  {label}: {s['port']:.4f} V port, {s['sink']:.4f} V sink, "
              f"misses: {', '.join(s['misses']) or 'none in model'}")
        if not inputs:
            print(f"  Boost {s['low']:.4f}-{s['high']:.4f} V, combined {s['normal_a']:.3f} A at 3.3 V, "
                  f"{s['brownout_a']:.3f} A at {s['brownout']:.4f} V, boost input {s['boost']:.4f} V")
            print(f"  Capacitive surge {s['inrush']:.3f} A, ideal bleed {s['discharge_ms']:.1f} ms")
            print(f"  VDD {s['controller']:.4f} V, cutoff headroom {s['margins']['cutoff peak']*1000:.1f} mV, "
                  f"USB trip headroom {s['margins']['USB input trip']:.3f} A")


def usb_report(with_route=False):
    """Compare the held J14 plan with a separately protected local USB-C source."""
    carrier, high = return_windows(ALT_CARRIER)["J13.1"]
    boost_max = USB_BOOST_V * (1 + USB_ERROR)
    boost_w = USB_SOURCE_A * HEADROOM * boost_max
    other_w = sum(r.watts for r in ALT_CARRIER) * HEADROOM
    port, end = usb_source_voltage()
    print("\nRemote alternative HOLD: dedicated USB-C source, separate 3V3_LOGIC")
    print(f"  J13.1: {carrier:.5f} A reserved, {high:.4f} A upper threshold sum, "
          f"{carrier+USB_SOURCE_A*HEADROOM:.5f} A reserved if routed via carrier")
    print(f"  Local TPS25821 port {port:.4f} V, cable end {end:.4f} V at {USB_VBUS_A:.2f} A")
    print(f"  Loop budget {(port-USB_PORT_MIN)*1000/USB_VBUS_A:.1f} mOhm, "
          f"40 mOhm contacts alone {usb_source_voltage(cable_ohm=.040)[1]:.4f} V, "
          f"25 mOhm plus 17 mV stress {usb_source_voltage(extra_v=BREAKER_STRESS_V)[1]:.4f} V")
    for tol in (.001, .01):
        rising, falling = usb_ovlo_window(tol)
        print(f"  OVLO divider at {tol*100:g}%: trip {rising[0]:.4f}-{rising[1]:.4f} V, "
              f"recovery {falling[0]:.4f}-{falling[1]:.4f} V")
    if with_route:
        feed, ground = j14_trace_drop()
        via = usb_source_voltage(route_drop=feed+ground)[0]
        print(f"  Via J14: +{feed*1000:.1f} mV supply and +{ground*1000:.1f} mV return drop, "
              f"port {via:.4f} V before harness losses")
    low, high = tps259474_window(680)
    print(f"  USB input breaker candidate {low:.3f}-{high:.3f} A, "
          f"reserved USB {boost_w:.4f} W and carrier {other_w:.4f} W")
    for bus in (3.0, 3.2, 3.5):
        boost_v, boost_a = usb_pack_branch(bus, boost_w)
        _, other_a = usb_pack_branch(bus, other_w)
        print(f"  {bus:.1f} V loaded bus: boost input {boost_v:.3f} V, {boost_a:.3f} A, "
              f"total {boost_a+other_a:.3f} A, USB trip margin {low-boost_a:+.3f} A, "
              f"boost input margin {boost_v-BOOST_INPUT_MIN:+.3f} V")
    # Contrast a TPS25810 with its full 250 mA VCONN allocation at the same setpoint.
    _, marked_a = usb_pack_branch(3.2, (USB_SOURCE_A + .250) * HEADROOM * boost_max)
    print(f"  TPS25810 with VCONN at 3.2 V: {marked_a:.3f} A, trip margin {low-marked_a:+.3f} A")
    report_usb_cable_study()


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


def report(with_route=False):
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
    usb_report(with_route)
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

    def test_alternate_usb_return(self):
        """Exclude the display branch from J13 and budget both I2C interface halves."""
        self.assertEqual({r.feed for r in ALT_CARRIER}, {"J13.3", "J13.4", "J1.1"})
        self.assertAlmostEqual(ALT_LOGIC.amps, .120)
        self.assertAlmostEqual(return_windows(ALT_CARRIER)["J13.1"][0], .65625)
        self.assertLess((REMOTE[0].loads[0].amps + ADAPTER_A) * HEADROOM, USB_VBUS_A)
        self.assertLess(USB_SOURCE_A * HEADROOM, tps259474_window(1330)[0])

    def test_alternate_usb_drop(self):
        """Expose a cable or carrier route that loses the provisional 4.75 V floor."""
        port, end = usb_source_voltage()
        self.assertAlmostEqual(port, 4.7996)
        self.assertGreater(end, 4.75)
        self.assertLess(usb_source_voltage(extra_v=BREAKER_STRESS_V)[1], USB_PORT_MIN)
        self.assertLess(usb_source_voltage(cable_ohm=.040)[1], USB_PORT_MIN)
        self.assertLess(usb_source_voltage(cable_ohm=.090)[1], 4.75)
        self.assertLess(usb_source_voltage(route_drop=.290)[0], 4.75)
        with self.assertRaises(ValueError):
            usb_source_voltage(route_drop=-.1)

    def test_usb_ovlo_tolerance(self):
        """Separate a narrow DC window from a wider divider that misses both bounds."""
        rising, falling = usb_ovlo_window()
        self.assertGreater(rising[0], USB_BOOST_V * (1+USB_ERROR))
        self.assertLess(rising[1], USB_PORT_MAX)
        self.assertLess(falling[1], USB_BOOST_V * (1-USB_ERROR))
        loose, _ = usb_ovlo_window(.01)
        self.assertLess(loose[0], USB_BOOST_V * (1+USB_ERROR))
        self.assertGreater(loose[1], USB_PORT_MAX)
        with self.assertRaises(ValueError):
            usb_ovlo_window(math.nan)

    def test_standalone_vbus(self):
        """Check CC controller supply and hot loop limits separately from the VBUS floor."""
        study = usb_cable_study()
        self.assertEqual(study["misses"], ())
        self.assertAlmostEqual(study["controller"], 4.96445, places=5)
        self.assertAlmostEqual(study["port"], 4.89740, places=5)
        self.assertAlmostEqual(study["sink"], 4.78490, places=5)
        self.assertEqual(usb_cable_study(cable_ohm=.080)["misses"], ("cable limit",))
        self.assertIn("display floor", usb_cable_study(cable_ohm=.110)["misses"])
        self.assertLess(usb_source_voltage(cable_ohm=.075)[1], USB_PORT_MIN)

    def test_standalone_regulation(self):
        """Challenge both sides of the protected voltage window independently."""
        study = usb_cable_study()
        self.assertAlmostEqual(study["low"], 5.00455, places=5)
        self.assertAlmostEqual(study["high"], 5.22970, places=5)
        self.assertAlmostEqual(study["margins"]["cutoff peak"], .013485, places=6)
        loose = usb_cable_study(tolerance=.01)["misses"]
        self.assertIn("OVLO nuisance", loose)
        self.assertIn("cutoff peak", loose)
        self.assertIn("OVLO nuisance", usb_cable_study(regulation_v=.065)["misses"])
        self.assertEqual(usb_cable_study(overshoot_v=.040)["misses"], ("cutoff peak",))

    def test_standalone_brownout(self):
        """Retain the pack, input breaker and boost failure cases under late shutdown."""
        study = usb_cable_study()
        self.assertAlmostEqual(study["normal_a"], 5.630, places=3)
        self.assertAlmostEqual(study["brownout_a"], 6.250, places=3)
        self.assertAlmostEqual(study["boost"], 2.76257, places=5)
        self.assertIn("boost minimum", usb_cable_study(sag_v=.150)["misses"])
        self.assertIn("USB input trip", usb_cable_study(efficiency=.75)["misses"])

    def test_standalone_attach(self):
        """A capacitive overload can fail both turn-on and discharge budgets."""
        study = usb_cable_study()
        self.assertAlmostEqual(study["inrush"], .216)
        self.assertAlmostEqual(study["discharge_ms"], 149.56, places=2)
        self.assertEqual(usb_cable_study(load_uf=330)["misses"], ("attach surge", "bleed time"))
        self.assertIn("attach surge", usb_cable_study(slew_v_ms=3)["misses"])
        for case in (dict(load_uf=0), dict(local_ohm=math.nan), dict(sag_v=-1),
                     dict(efficiency=1.1), dict(tolerance=1), dict(regulation_v=math.inf)):
            with self.assertRaises(ValueError):
                usb_cable_study(**case)

    def test_loaded_usb_branch(self):
        """Check reserve against loaded voltage, cable mode and input trip floor."""
        load = USB_SOURCE_A * HEADROOM * USB_BOOST_V * (1 + USB_ERROR)
        volts, amps = usb_pack_branch(3.2, load)
        self.assertAlmostEqual(volts * amps * EFFICIENCY, load)
        self.assertAlmostEqual(volts + amps * (.010 + TPS259474_OHM), 3.2)
        trip = tps259474_window(680)[0]
        self.assertLess(amps, trip)
        self.assertGreater(usb_pack_branch(3.2, load * (USB_SOURCE_A + .250) / USB_SOURCE_A)[1], trip)
        self.assertAlmostEqual(usb_pack_branch(3.0, load)[0]-BOOST_INPUT_MIN, .069, places=3)
        self.assertLess(usb_pack_branch(2.93, load)[0], BOOST_INPUT_MIN)
        for case in ((3.2, math.nan), (0, load), (3.2, load, -.1), (3.2, load, 1)):
            with self.assertRaises(ValueError):
                usb_pack_branch(*case)
        with self.assertRaises(ValueError):
            tps259474_window(0)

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
    parser.add_argument("--usb-route", action="store_true", help="Include J14 routed losses using KiCad Python")
    args = parser.parse_args()
    if args.test:
        unittest.main(argv=[__file__])
    else:
        report(args.usb_route)

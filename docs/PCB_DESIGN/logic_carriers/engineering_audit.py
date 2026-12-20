"""Independent connection and nominal mechanical checks for the logic carriers.

Run with KiCad Python to inspect the actual PCBs. The geometric assumptions are
provisional and cannot establish purchased-module or enclosure fit.
"""
import csv
from dataclasses import dataclass
import math
from pathlib import Path
import re
from typing import NamedTuple

from carrier_model import boat, remote

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
BOAT_GPIO = ("GNSS_TX", "GNSS_RX", "E22_NRST", "I2C_SCL", "E22_M0", "E22_M1",
             "E22_TX", "E22_RX", "I2C_SDA", "NRF_CSN", "NRF_CE", "NRF_MOSI",
             "NRF_SCK", "NRF_MISO", "E22_AUX")
BODY = (5.13, 4.3, 67.87, 29.7)
HEAD_RADIUS = 3.0  # Assumed 6 mm screw head, without a washer.

# E22-T manual rev 2.0, section 3.1, UART T22S only. Pad numbers are on
# the module, not the carrier or a third-party breakout. The two supplies
# are alternative sources for VCC on different boards.
E22_TARGETS = {"5V_MAIN": "VCC", "5V_E22": "VCC", "GND": "GND",
               "E22_TX": "RXD", "E22_RX": "TXD", "E22_NRST": "NRST",
               "E22_AUX": "AUX", "E22_M0": "M0", "E22_M1": "M1"}
E22_PADS = {"GND": (2, 8, 11, 13, 14, 15, 16, 19, 26),
            "VCC": (25,), "RXD": (22,), "TXD": (23,), "NRST": (1,),
            "AUX": (24,), "M0": (20,), "M1": (21,)}
SC18_TARGETS = {
    "3V3_LOGIC": ("SC18IS606-EVB JP2.5 (3V3)", "Vendor header"),
    "GND": ("SC18IS606-EVB JP2.4 (GND)", "Vendor header"),
    "I2C_SDA": ("SC18IS606-EVB JP2.6 (SDA)", "Vendor header"),
    "I2C_SCL": ("SC18IS606-EVB JP2.3 (SCL)", "Vendor header"),
    "NRF_SCK": ("SC18IS606-EVB JP1.2 (SPICLK)", "Vendor header"),
    "NRF_MOSI": ("SC18IS606-EVB JP1.3 (MOSI)", "Vendor header"),
    "NRF_MISO": ("SC18IS606-EVB JP1.4 (MISO)", "Vendor header"),
    "NRF_CSN": ("SC18IS606-EVB JP1.7 (-CS0)", "Vendor header"),
}
SC16_TARGETS = {
    "3V3_LOGIC": "SC16IS750 verified 3V3 input only (confirm regulator path)", "GND": "SC16IS750 GND",
    "I2C_SDA": "SC16IS750 SDA", "I2C_SCL": "SC16IS750 SCL",
    "E22_TX": "SC16IS750 TX output", "E22_RX": "SC16IS750 RX input",
    "E22_M0": "SC16IS750 GPIO0", "E22_M1": "SC16IS750 GPIO1",
    "E22_AUX": "SC16IS750 GPIO2", "E22_NRST": "SC16IS750 GPIO3",
}
# Sirius i5344 reference only. Other PA/LNA modules can have different headers.
NRF_TARGETS = {
    "3V3_RF": "2 VCC", "GND": "1 GND", "NRF_SCK": "5 SCK",
    "NRF_MOSI": "6 MOSI", "NRF_MISO": "7 MISO", "NRF_CSN": "4 CSN", "NRF_CE": "3 CE",
}
I2C_TARGETS = {"GND": "GND", "I2C_SDA": "SDA", "I2C_SCL": "SCL"}
BUTTON_PINS = {
    "KEY_MENU": "GPA0", "KEY_CAL": "GPA1", "KEY_HOME": "GPA2", "KEY_STOP": "GPA3",
    "KEY_HL": "GPB0", "KEY_HR": "GPB1", "KEY_KL": "GPB2", "KEY_KR": "GPB3",
    "KEY_LIGHT": "GPB4", "KEY_SPEED": "GPB5", "KEY_BACK": "GPB6",
}
# Adafruit Eagle header identifiers, not IC pad numbers or JST positions.
ADAFRUIT_BUS = {"3V3_LOGIC": (1, "VIN"), "GND": (2, "GND"),
                "I2C_SDA": (4, "SDA"), "I2C_SCL": (3, "SCL")}
ADC_HEADERS = {"ADC_LX": (5, "AIN0"), "ADC_LY": (4, "AIN1"),
               "ADC_RX": (3, "AIN2"), "ADC_RY": (2, "AIN3")}


@dataclass(frozen=True)
class Crimp:
    """Carrier contact limits from JST and one candidate stranded wire size."""
    terminal: str
    awg_range: tuple
    od_range: tuple
    awg: int
    od_mm: float

    def accepts(self, awg, od_min, od_max):
        """Check the full insulation tolerance interval against the contact drawing."""
        return (awg in range(self.awg_range[0], self.awg_range[1] + 1)
                and self.od_range[0] <= od_min <= od_max <= self.od_range[1])


# Candidate stock is specified at nominal OD +/-0.05 mm for the carrier end.
# A module pigtail of another gauge needs its own reviewed transition.
CRIMPS = {
    "VHR": Crimp("SVH-21T-P1.1", (18, 22), (1.7, 3.0), 22, 1.80),
    "XHP": Crimp("SXH-001T-P0.6", (22, 28), (0.9, 1.9), 26, 1.00),
    "PHR": Crimp("SPH-002T-P0.5S", (24, 30), (0.8, 1.5), 26, 1.00),
    "ZHR": Crimp("SZH-002T-P0.5", (26, 28), (0.8, 1.1), 26, 1.00),
}


def contact_for(mate):
    """Return a reviewed carrier-side candidate or reject an unsupported wire."""
    crimp = CRIMPS[mate.split("-")[0]]
    if not crimp.accepts(crimp.awg, crimp.od_mm - 0.05, crimp.od_mm + 0.05):
        raise ValueError(f"{mate} wire exceeds contact limits")
    return crimp


def housing(part):
    """Match only the reviewed vertical headers and populated circuit counts."""
    if not part.footprint.startswith("Connector_JST:"):
        return ""
    n = len(part.nets)
    options = (
        ("VH", (2, 4, 6, 7, 8), f"B{n}P-VH", "3.96", f"VHR-{n}N"),
        ("XH", (2, 4, 5, 6, 8, 9, 10, 15), f"B{n}B-XH-A", "2.50", f"XHP-{n}"),
        ("PH", (2, 4, 8), f"B{n}B-PH-K", "2.00", f"PHR-{n}"),
        ("ZH", (4,), f"B{n}B-ZR", "1.50", f"ZHR-{n}"),
    )
    for series, sizes, header, pitch, mate in options:
        expected = f"Connector_JST:JST_{series}_{header}_1x{n:02d}_P{pitch}mm_Vertical"
        if n in sizes and part.footprint == expected:
            return mate
    raise ValueError(f"{part.ref} needs a renewed mating connector review")


class HeaderGeometry(NamedTuple):
    """Top-entry JST dimensions from the manufacturer drawings in the review guide."""
    pitch_mm: float
    height_mm: float

    @property
    def escape_mm(self):
        """Allow a provisional 10 mm of straight wire above a mated housing."""
        return self.height_mm + 10

    def point(self, part, pin):
        """Locate a pad in PCB top view, origin at the upper left and Y down."""
        if part.angle != 0 or not 1 <= pin <= len(part.nets):
            raise ValueError(f"{part.ref}.{pin} needs a renewed pin-position review")
        return round(part.x+(pin-1)*self.pitch_mm, 3), part.y


HEADER_GEOMETRY = {"VHR": HeaderGeometry(3.96, 16.5), "XHP": HeaderGeometry(2.5, 9.8),
                   "PHR": HeaderGeometry(2.0, 8.0), "ZHR": HeaderGeometry(1.5, 5.6)}


def header_geometry(part):
    """Accept only the vertical single-row JST plugs and reviewed footprint pitch."""
    family = housing(part).split("-")[0]
    geometry = HEADER_GEOMETRY.get(family)
    if not geometry or f"_P{geometry.pitch_mm:.2f}mm_" not in part.footprint:
        raise ValueError(f"{part.ref} has no reviewed JST dimensions")
    return geometry


def shared_housings(boat_parts, remote_parts):
    """List physically matching plugs across boards even when pin roles differ."""
    result = {}
    for b in boat_parts:
        mate = housing(b)
        if mate:
            for r in remote_parts:
                if housing(r) == mate:
                    result[b.ref, r.ref] = (mate, tuple(
                        i for i, (x, y) in enumerate(zip(b.nets, r.nets), 1) if x != y))
    return result


def check_e22_pads():
    """Keep disputed pad 3 and all non-harness pads out of both adapter proposals."""
    # 3–7 are NC in the manual. The table skips 9, 10, 17 and 18, and 12 is RF.
    # Use an allowlist to prevent an unreviewed pad being added to any net.
    if E22_PADS.get("GND") != (2, 8, 11, 13, 14, 15, 16, 19, 26):
        raise ValueError("E22 common ground pads changed. Keep module pad 3 unconnected.")
    if set(E22_PADS) != set(E22_TARGETS.values()) or any(
            E22_PADS.get(name) != (number,) for name, number in
            (("NRST", 1), ("M0", 20), ("M1", 21), ("RXD", 22), ("TXD", 23), ("AUX", 24), ("VCC", 25))):
        raise ValueError("E22 signal or power pad outside the reviewed T22S assignment")


def adapter_target(board, ref, pin, net):
    """Return a documented endpoint and its evidence level for one carrier pin."""
    if net is None:
        return "No connection", "NC"
    if (board, ref) == ("boat", "JP1"):
        return "Removable 5V isolation link", "Carrier link"
    if board == "boat" and ref in ("J1", "J2"):
        header = "J1" if ref == "J1" else "J3"
        return f"DevKit {header}.{pin}", "Project crosswalk"
    if (board, ref) in (("boat", "J8"), ("remote", "J12")):
        check_e22_pads()
        name = E22_TARGETS[net]
        pads = E22_PADS[name]
        if name == "GND":
            return (f"E22 breakout GND (pads {'/'.join(map(str, pads))}, pad 3 NC - leave isolated)",
                    "Manual rev 2.0 section 3.1, global table conflicts")
        return f"E22 {name} pad {pads[0]}", "Vendor pad"
    if (board, ref) == ("remote", "J10"):
        return SC18_TARGETS[net]
    if (board, ref) == ("remote", "J11"):
        return SC16_TARGETS[net], "Signal label"
    if (board, ref) in (("boat", "J7"), ("remote", "J9")):
        return "Sirius i5344 pin " + NRF_TARGETS[net], "Seller drawing"
    if board == "boat" and ref in ("J4", "J5", "J6"):
        module = {"J4": "GY-91", "J5": "INA231", "J6": "MCP23017"}[ref]
        supply = "VIN" if ref == "J4" else "VCC"
        label = supply if net == "3V3_SENSOR" else I2C_TARGETS[net]
        return f"{module} {label}", "Signal label"
    if board == "remote" and ref in ("J6", "J7", "J8"):
        module = {"J6": "#5346 MCP23017 0x20", "J7": "#5346 MCP23017 0x21",
                  "J8": "#1085 ADS1115 0x4A"}[ref]
        if net in ADAFRUIT_BUS:
            header = "JP2" if ref == "J8" else "JP5"
            position, name = ADAFRUIT_BUS[net]
        elif ref == "J8":
            header = "JP1"
            position, name = ADC_HEADERS[net]
        else:
            pins = BUTTON_PINS if ref == "J6" else {"NRF_CE": "GPA0", "KEY_OK": "GPA4"}
            name = pins[net]
            header = {"GPA": "JP2", "GPB": "JP6"}[name[:3]]
            position = int(name[3:]) + 1
        return f"Adafruit {module} {header}.{position} ({name})", "Vendor PCB reference"
    if (board, ref) == ("boat", "J3"):
        labels = {"5V_MAIN": "M100 PRO VCC", "GND": "M100 PRO GND",
                  "GNSS_TX": "M100 PRO RX", "GNSS_RX": "M100 PRO TX",
                  "I2C_SDA": "M100 PRO SDA", "I2C_SCL": "M100 PRO SCL"}
        return labels[net], "Signal label"
    if (board, ref) == ("remote", "J1"):
        labels = {"3V3_LOGIC": "Waveshare H7 VCC only after H8 verification",
                  "GND": "Waveshare H7 GND", "I2C_SDA": "Waveshare H7 SDA",
                  "I2C_SCL": "Waveshare H7 SCL"}
        return labels[net], "Signal label"
    return "Check selected harness or module", "Unmapped"


def firmware_text(path):
    """Keep commented-out assignments from satisfying a wiring check."""
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", path.read_text(encoding="utf-8-sig"), flags=re.S)


def constants(path):
    """Read only complete literal assignments, never the prefix of an expression."""
    return {k: int(v, 0) for k, v in re.findall(
        r"\b([A-Z][A-Z0-9_]*)\s*=\s*(-?0x[0-9a-fA-F]+|-?\d+)[uUlL]*\s*[,;]",
        firmware_text(path))}


def joystick_defaults_match():
    """Check both aggregate field order and the ADC channels used by the no-argument call."""
    source = firmware_text(ROOT / "Remote/source/joystick_adc.h")
    config = re.search(r"struct\s+JoystickAdcConfig\s*\{([^}]*)\}", source)
    if not config:
        return False
    fields = [field.split() for field in config[1].split(";") if field.strip()]
    expected = ["address", "channelLeftX", "channelLeftY", "channelRightX", "channelRightY"]
    default = re.search(r"\bjoystickAdc_begin\s*\([^)]*=\s*\{([^}]*)\}\s*\)", source)
    return (fields == [["uint8_t", name] for name in expected] and default is not None and
            re.sub(r"\s+", "", default[1]) == "remote_pins::ADS1115_AXES,0,1,2,3")


def audit_connections(boat_parts, remote_parts):
    """Check firmware crosswalk, supply keying, defaults and critical harness pins."""
    errors = []
    def require(condition, message):
        """Collect failures so one run exposes all independent problems."""
        if not condition:
            errors.append(message)

    b = {p.ref: p for p in boat_parts}
    r = {p.ref: p for p in remote_parts}
    # An added branch on an otherwise correct net can defeat a default state
    # or join rails. Review the inventory before accepting any new component.
    for label, parts, index, counts in (
            ("Boat", boat_parts, b, {"J": 11, "JP": 1, "R": 4, "C": 2, "TP": 9}),
            ("Remote", remote_parts, r, {"J": 14, "R": 8, "C": 6, "TP": 9})):
        expected = {f"{kind}{n}" for kind, count in counts.items() for n in range(1, count+1)}
        require(len(parts) == len(index), f"{label} duplicate component reference")
        require(set(index) == expected, f"{label} component inventory changed: {sorted(index.keys() ^ expected)}")
        if not expected.issubset(index):
            return errors  # The remaining checks require all named parts.
        for ref, part in index.items():
            kind = ref[0] if ref.startswith(("R", "C")) else "connector"
            require(part.kind == kind, f"{label} {ref} component type changed")
            require(not part.dnp or kind == "R", f"{label} {ref} unexpectedly unpopulated")
    shared = shared_housings(boat_parts, remote_parts)
    expected_shared = {
        **{(ref, "J1"): ("XHP-4", (1, 3, 4)) for ref in ("J4", "J5", "J6")},
        ("J7", "J9"): ("VHR-7N", ()),
        ("J8", "J12"): ("VHR-8N", (1, 5, 6, 7, 8)),
        ("J9", "J14"): ("VHR-2N", (1,)),
    }
    require(shared == expected_shared, "Cross-board plug compatibility changed, review cable labels")
    fw = constants(ROOT / "Boat/source/boat_pin_assignments.h")
    for key, value in {"QMC5883L_ADDR": 0x0D, "MPU9250_ADDR": 0x68, "BMP280_ADDR": 0x76,
                       "INA231_ADDR": 0x40, "MCP_ADDR": 0x27, "NRF_IRQ": -1, "GNSS_PPS": -1}.items():
        require(fw.get(key) == value, f"Boat firmware {key} changed, review adapter wiring")
    gpio = {fw[n]: n for n in BOAT_GPIO if n in fw}
    require(len(gpio) == len(BOAT_GPIO), "Boat firmware GPIO constants missing or duplicated")
    crosswalk = ROOT / "Boat/docs/BOAT_R20_GPIO_RESOURCE_CROSSWALK.csv"
    with crosswalk.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == 44, "Boat crosswalk must contain 44 header positions")
    seen, assigned = set(), []
    for row in rows:
        header, pin, signal = row["Header"], int(row["Pin"]), row["Signal"]
        seen.add((header, pin))
        if header not in ("J1", "J3") or not 1 <= pin <= 22:
            errors.append(f"Invalid Boat crosswalk position {header}.{pin}")
            continue
        expected = "GND" if signal == "G" else "DEVKIT_EN" if signal == "RST" else "DEVKIT_5V" if signal == "5V" else None
        if signal.startswith("GPIO"):
            expected = gpio.get(int(signal[4:]))
        ref = "J1" if header == "J1" else "J2"
        require(len(b[ref].nets) == 22 and b[ref].nets[pin-1] == expected,
                f"Boat {ref}.{pin} differs from {header} {signal}")
        if signal.startswith("GPIO") and expected is not None:
            assigned.append(expected)
            require(row["Voltage_Domain"] == "3V3" and row["Constraint"] == "GENERAL" and
                    row["Proposed_Logical_Function"].startswith(expected + "_"),
                    f"Boat {ref}.{pin} voltage, reservation or function differs for {expected}")
    require(len(seen) == 44, "Duplicate or missing Boat crosswalk positions")
    require(sorted(assigned) == sorted(BOAT_GPIO), "Missing or duplicated Boat GPIO role on DevKit headers")
    remote_fw = constants(ROOT / "Remote/source/remote_pin_assignments.h")
    for key, value in {"I2C_SDA": 8, "I2C_SCL": 9, "BUTTONS_MCP": 0x20, "RADIO_IO_MCP": 0x21,
                       "ADS1115_AXES": 0x4A, "SC18IS606_NRF": 0x28, "SC16IS750_E22": 0x48,
                       "NRF_CE_GPA": 0, "OK_GPA": 4, "E22_M0_GPIO": 0, "E22_M1_GPIO": 1,
                       "E22_AUX_GPIO": 2, "E22_NRST_GPIO": 3,
                       "NRF_DIRECT_CE": -1, "NRF_DIRECT_CSN": -1, "NRF_DIRECT_IRQ": -1,
                       "BUTTON_BANK_COUNT": 15, "PHYSICAL_BUTTON_COUNT": 12,
                       "BUTTON_MENU_ID": 0, "BUTTON_STOP_ID": 3}.items():
        require(remote_fw.get(key) == value, f"Remote firmware {key} changed; review harness")
    require(joystick_defaults_match(), "Remote joystick ADC default channel order changed")
    for channel, axis in enumerate(("LX", "LY", "RX", "RY")):
        require(ADC_HEADERS.get(f"ADC_{axis}") == (5-channel, f"AIN{channel}"),
                f"Remote J8 {axis} adapter channel changed")
    for net in ("E22_M0", "E22_M1", "E22_AUX", "E22_NRST"):
        pin = remote_fw.get(net + "_GPIO")
        require(SC16_TARGETS.get(net) == f"SC16IS750 GPIO{pin}",
                f"Remote J11 {net} bridge pin differs from firmware")
    # Only the first 11 switches use the button MCP. OK shares the second
    # expander with nRF CE and must never be treated as another GPB input.
    left = ("KEY_MENU", "KEY_CAL", "KEY_HOME", "KEY_STOP")
    right = ("KEY_HL", "KEY_HR", "KEY_KL", "KEY_KR", "KEY_LIGHT", "KEY_SPEED", "KEY_BACK")
    expected_keys = {key: f"GP{port}{i}" for port, bank in (("A", left), ("B", right))
                     for i, key in enumerate(bank)}
    require(BUTTON_PINS == expected_keys, "Remote button expander mapping changed")
    bus = ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL")
    # These are carrier-side pin orders. A change requires a deliberate harness review.
    contracts = ((b, "J3", ("5V_MAIN", "GND", "GNSS_TX", "GNSS_RX", "I2C_SCL", "I2C_SDA")),
                 *((b, ref, ("3V3_SENSOR", "GND", "I2C_SCL", "I2C_SDA")) for ref in ("J4", "J5", "J6")),
                 (r, "J1", bus),
                 (r, "J2", ("3V3_LOGIC", "GND", "JOY_LX", "JOY_LY")),
                 (r, "J3", ("3V3_LOGIC", "GND", "JOY_RX", "JOY_RY")),
                 (r, "J4", ("GND", *left)), (r, "J5", ("GND", *right, "KEY_OK")),
                 (r, "J6", (*bus, *left, *right)), (r, "J7", (*bus, "NRF_CE", "KEY_OK")),
                 (r, "J8", (*bus, "ADC_LX", "ADC_LY", "ADC_RX", "ADC_RY")),
                 (b, "J9", ("5V_MAIN", "GND")), (b, "J10", ("3V3_RF", "GND")),
                 (b, "J11", ("3V3_SENSOR", "GND")), (b, "JP1", ("5V_MAIN", "DEVKIT_5V")),
                 (b, "J7", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J9", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J13", ("GND", "SYS_5V", "3V3_RF", "5V_E22")), (r, "J14", ("SYS_5V", "GND")),
                 (r, "J10", (*bus, "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN")),
                 (r, "J11", (*bus, "E22_RX", "E22_TX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST")))
    for parts, ref, nets in contracts:
        label = "Boat" if parts is b else "Remote"
        require(parts[ref].nets == nets, f"{label} {ref} harness contract changed")
    try:
        check_e22_pads()
    except ValueError as exc:
        errors.append(str(exc))
    e22_nets = ("GND", "E22_TX", "E22_RX", "E22_NRST", "E22_AUX", "E22_M0", "E22_M1")
    require(b["J8"].nets == ("5V_MAIN", *e22_nets), "Boat E22 adapter order changed")
    require(r["J12"].nets == ("5V_E22", "GND", "E22_TX", "E22_RX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST"),
            "Remote E22 adapter order changed")
    for label, parts, ref, mapping in (("Boat", b, "J8", E22_TARGETS),
                                      ("Remote", r, "J12", E22_TARGETS),
                                      ("Remote", r, "J10", SC18_TARGETS),
                                      ("Remote", r, "J11", SC16_TARGETS)):
        expected = set(mapping)
        if mapping is E22_TARGETS:
            expected.discard("5V_E22" if label == "Boat" else "5V_MAIN")
        require(ref in parts and set(parts[ref].nets) == expected,
                f"{label} {ref} adapter endpoint coverage changed")
    # Modules may already supply parallel pull-ups. Recheck the whole bus
    # before fitting either optional part or adding any other line resistor.
    for label, parts, rail, scl, sda in (("Boat", b, "3V3_SENSOR", "R3", "R4"),
                                        ("Remote", r, "3V3_LOGIC", "R7", "R8")):
        pulls = {p.ref: (p.nets, p.value, p.dnp) for p in parts.values()
                 if p.kind == "R" and {"I2C_SCL", "I2C_SDA"}.intersection(p.nets)}
        require(pulls == {scl: (("I2C_SCL", rail), "4k7 DNP", True),
                          sda: (("I2C_SDA", rail), "4k7 DNP", True)},
                f"{label} I2C pull-ups must stay unpopulated on the planned 3.3 V rail")
    for label, parts, ce, csn in (("Boat", b, "R1", "R2"), ("Remote", r, "R5", "R6")):
        require(parts[ce].nets == ("NRF_CE", "GND") and parts[ce].value == "47k" and not parts[ce].dnp,
                f"{label} CE default must be fitted pull-down")
        require(parts[csn].nets == ("NRF_CSN", "3V3_RF") and parts[csn].value == "10k" and not parts[csn].dnp,
                f"{label} CSN default must be fitted pull-up")
        headers = [p for p in parts.values() if p.ref.startswith("J") and not p.ref.startswith("JP")
                   and not p.footprint.startswith("Connector_PinSocket")]
        for i, a in enumerate(headers):
            for other in headers[i+1:]:
                require(a.footprint != other.footprint or a.nets == other.nets,
                        f"{label} {a.ref}/{other.ref} interchangeable with different pinouts")
        require(not any(n and n.startswith(("SONAR", "MOTOR", "MDD", "SOLENOID"))
                        for p in parts.values() for n in p.nets), f"{label} contains excluded outputs")
    for label, parts, bypass, bulk, probes in (
            ("Boat", b, "C1", "C2", ("GND", "5V_MAIN", "3V3_RF", "3V3_SENSOR", "I2C_SDA",
                                     "I2C_SCL", "E22_TX", "E22_RX", "DEVKIT_EN")),
            ("Remote", r, "C5", "C6", ("GND", "SYS_5V", "3V3_LOGIC", "3V3_RF", "5V_E22",
                                       "I2C_SDA", "I2C_SCL", "E22_TX", "E22_RX"))):
        # Pin 1 of the polarized radial capacitor must remain on the RF supply.
        for ref, value in ((bypass, "100n 16V"), (bulk, "10u 10V")):
            require(parts[ref].nets == ("3V3_RF", "GND") and parts[ref].value == value,
                    f"{label} {ref} RF decoupling value, rail or polarity changed")
        for i, net in enumerate(probes, 1):
            probe = parts[f"TP{i}"]
            require(probe.nets == (net,) and probe.value == net, f"{label} TP{i} must probe {net}")
    for i, axis in enumerate(("LX", "LY", "RX", "RY"), 1):
        series, shunt = r[f"R{i}"], r[f"C{i}"]
        require(series.nets == (f"JOY_{axis}", f"ADC_{axis}") and series.value == "1k" and not series.dnp,
                f"Remote {axis} series filter changed")
        require(shunt.nets == (f"ADC_{axis}", "GND") and shunt.value == "100n 16V",
                f"Remote {axis} shunt filter changed")
    return errors


def distance_to_box(x, y, box):
    """Return the shortest planar distance from a point to a rectangle."""
    left, top, right, bottom = box
    return math.hypot(max(left-x, 0, x-right), max(top-y, 0, y-bottom))


def overlaps(a, b):
    """Test positive-area intersection of two axis-aligned rectangles."""
    return a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]


def jumper_obstacles(boxes, width=6.0, depth=4.0):
    """Screen a centred trial shunt against adjacent front courtyards in plan.

    The assumed body includes no grip clearance, cable overhang or tool sweep.
    """
    left, top, right, bottom = boxes["JP1"]
    x, y = (left + right) / 2, (top + bottom) / 2
    body = (x - width/2, y - depth/2, x + width/2, y + depth/2)
    return sorted(ref for ref, box in boxes.items() if ref != "JP1" and overlaps(body, box))


def audit_pcb_parts(footprints, parts):
    """Compare actual KiCad pad nets and population against the reviewed model.

    Check the copper-side assignments independently of the schematic export.
    Explicit no-connects have individual KiCad net names. Only the four
    unconnected mounting holes are board-only items outside the model.
    """
    errors = []
    holes = {"H1", "H2", "H3", "H4"}
    expected = {p.ref for p in parts} | holes
    if footprints.keys() != expected:
        errors.append(f"PCB footprint inventory changed: {sorted(footprints.keys() ^ expected)}")
    for ref in holes.intersection(footprints):
        if any(pad.GetNetname() for pad in footprints[ref].Pads()):
            errors.append(f"{ref} mounting hole carries a net")
    for part in parts:
        if part.ref not in footprints:
            continue
        fp = footprints[part.ref]
        if fp.GetFPID().GetUniStringLibId() != part.footprint or fp.GetValue() != part.value:
            errors.append(f"{part.ref} PCB footprint or value differs from model")
        if fp.IsDNP() != part.dnp or fp.IsExcludedFromBOM() != part.ref.startswith("TP"):
            errors.append(f"{part.ref} PCB population or BOM exclusion differs from model")
        pads = sorted((pad.GetNumber(), pad.GetNetname()) for pad in fp.Pads())
        nets = sorted((str(i), "/" + n if n else f"unconnected-({part.ref}-Pad{i})")
                      for i, n in enumerate(part.nets, 1))
        if pads != nets:
            errors.append(f"{part.ref} PCB pad nets differ from model")
    return errors


def audit_geometry(path, size, is_boat):
    """Inspect actual board population, stack, courtyards and mounting clearances."""
    import pcbnew as pcb
    board = pcb.LoadBoard(str(path))
    errors = []
    bounds = board.GetBoardEdgesBoundingBox()
    actual = tuple(pcb.ToMM(v) for v in (bounds.GetLeft(), bounds.GetTop(), bounds.GetRight(), bounds.GetBottom()))
    if any(abs(a-b) > 0.06 for a, b in zip(actual, (0, 0, *size))):
        errors.append(f"Unexpected outline bounds {actual}")
    if board.GetCopperLayerCount() != 4 or abs(pcb.ToMM(board.GetDesignSettings().GetBoardThickness()) - 1.6) > 0.001:
        errors.append("PCB differs from assumed 4-layer, 1.6 mm stack")
    items = list(board.GetFootprints())
    footprints = {f.GetReference(): f for f in items}
    if len(footprints) != len(items):
        errors.append("Duplicate PCB footprint reference")
    parts = (boat if is_boat else remote)()[2]
    errors += audit_pcb_parts(footprints, parts)
    if errors:
        return [f"{path.name}: {error}" for error in errors]
    # Checking nets alone misses a correctly numbered but rotated or relocated
    # plug. Compare every schedule position with actual front-layer copper.
    for part in parts:
        if not housing(part):
            continue
        fp = footprints[part.ref]
        if fp.IsFlipped():
            errors.append(f"{part.ref}: header moved to the back face")
        geometry = header_geometry(part)
        for pad in fp.Pads():
            pin = int(pad.GetNumber())
            expected = geometry.point(part, pin)
            actual = tuple(pcb.ToMM(v) for v in pad.GetPosition())
            if math.dist(actual, expected) > .01:
                errors.append(f"{part.ref}.{pin}: JST position differs from schedule")
    boxes = {}
    for ref, footprint in footprints.items():
        court = footprint.GetCourtyard(pcb.F_CrtYd)
        if not court.OutlineCount():
            errors.append(f"{ref}: missing front courtyard")
            continue
        box = court.BBox()
        boxes[ref] = tuple(pcb.ToMM(v) for v in (box.GetLeft(), box.GetTop(), box.GetRight(), box.GetBottom()))
        l, t, r, b = boxes[ref]
        if l < -0.01 or t < -0.01 or r > size[0]+0.01 or b > size[1]+0.01:
            errors.append(f"{ref}: courtyard outside board")
        if is_boat and ref not in ("J1", "J2") and not ref.startswith("H") and overlaps(boxes[ref], BODY):
            errors.append(f"{ref}: courtyard intersects nominal DevKit body")
    for ref, f in footprints.items():
        if not ref.startswith("H"):
            continue
        pos = f.GetPosition()
        x, y = pcb.ToMM(pos.x), pcb.ToMM(pos.y)
        if min(x, y, size[0]-x, size[1]-y) < HEAD_RADIUS:
            errors.append(f"{ref}: assumed screw head exceeds board edge")
        if is_boat and distance_to_box(x, y, BODY) < HEAD_RADIUS:
            errors.append(f"{ref}: assumed screw head overlaps nominal DevKit body")
        for other, box in boxes.items():
            if other != ref and not other.startswith("H") and distance_to_box(x, y, box) < HEAD_RADIUS:
                errors.append(f"{ref}: assumed screw head overlaps {other} courtyard")
    if is_boat:
        if "JP1" in boxes:
            for other in jumper_obstacles(boxes):
                errors.append(f"Trial 6 x 4 mm JP1 shunt overlaps {other} courtyard")
        for ref, y in (("J1", 5.57), ("J2", 28.43)):
            pads = {p.GetNumber(): p for p in footprints[ref].Pads()}
            for i in range(22):
                pos = pads[str(i+1)].GetPosition()
                if math.hypot(pcb.ToMM(pos.x)-(66.47-i*2.54), pcb.ToMM(pos.y)-y) > 0.01:
                    errors.append(f"{ref}.{i+1}: nominal socket position mismatch")
    return errors


def main():
    """Run connection and actual-CAD checks, returning a failure on any finding."""
    bname, bsize, bp, _ = boat()
    rname, rsize, rp, _ = remote()
    errors = audit_connections(bp, rp)
    errors += audit_geometry(HERE / "boat" / f"{bname}.kicad_pcb", bsize, True)
    errors += audit_geometry(HERE / "remote" / f"{rname}.kicad_pcb", rsize, False)
    if errors:
        raise SystemExit("\n".join(errors))
    print("PASS: firmware crosswalk, keyed harnesses, defaults, PCB population, pad nets and nominal geometry")
    print("LIMIT: assumes a 6 mm screw head and reference DevKit outline; physical fit remains open")


if __name__ == "__main__":
    main()

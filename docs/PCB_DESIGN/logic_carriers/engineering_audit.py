"""Independent connection and nominal mechanical checks for the logic carriers.

Run with KiCad Python to inspect the actual PCBs. The geometric assumptions are
provisional and cannot establish purchased-module or enclosure fit.
"""
import csv
from dataclasses import dataclass
import math
from pathlib import Path
import re

from carrier_model import boat, remote

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
BOAT_GPIO = ("GNSS_TX", "GNSS_RX", "E22_NRST", "I2C_SCL", "E22_M0", "E22_M1",
             "E22_TX", "E22_RX", "I2C_SDA", "NRF_CSN", "NRF_CE", "NRF_MOSI",
             "NRF_SCK", "NRF_MISO", "E22_AUX")
BODY = (5.13, 4.3, 67.87, 29.7)
HEAD_RADIUS = 3.0  # Assumed 6 mm screw head, without a washer.

# Targets describe adapter endpoints. Pad numbers apply only to the named
# manufacturer part, viewed using its own drawing. Other entries are labels.
E22_TARGETS = {
    "5V_MAIN": ("E22 VCC pad 25", "Vendor pad"),
    "5V_E22": ("E22 VCC pad 25", "Vendor pad"),
    "GND": ("E22 GND pads per vendor land pattern", "Vendor label"),
    "E22_TX": ("E22 RXD pad 22", "Vendor pad"),
    "E22_RX": ("E22 TXD pad 23", "Vendor pad"),
    "E22_NRST": ("E22 NRST pad 1", "Vendor pad"),
    "E22_AUX": ("E22 AUX pad 24", "Vendor pad"),
    "E22_M0": ("E22 M0 pad 20", "Vendor pad"),
    "E22_M1": ("E22 M1 pad 21", "Vendor pad"),
}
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
        return E22_TARGETS[net]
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


def constants(path):
    """Read integer firmware constants used by the independent checks."""
    return {k: int(v, 0) for k, v in re.findall(
        r"\b([A-Z][A-Z0-9_]*)\s*=\s*(-?0x[0-9a-fA-F]+|-?\d+)\b",
        path.read_text(encoding="utf-8-sig"))}


def audit_connections(boat_parts, remote_parts):
    """Check firmware crosswalk, supply keying, defaults and critical harness pins."""
    errors = []
    def require(condition, message):
        """Collect failures so one run exposes all independent problems."""
        if not condition:
            errors.append(message)

    b = {p.ref: p for p in boat_parts}
    r = {p.ref: p for p in remote_parts}
    shared = shared_housings(boat_parts, remote_parts)
    expected_shared = {
        **{(ref, "J1"): ("XHP-4", (1, 3, 4)) for ref in ("J4", "J5", "J6")},
        ("J7", "J9"): ("VHR-7N", ()),
        ("J8", "J12"): ("VHR-8N", (1, 5, 6, 7, 8)),
        ("J9", "J14"): ("VHR-2N", (1,)),
    }
    require(shared == expected_shared, "Cross-board plug compatibility changed, review cable labels")
    fw = constants(ROOT / "Boat/source/boat_pin_assignments.h")
    require(fw.get("MCP_ADDR") == 0x27 and fw.get("INA231_ADDR") == 0x40,
            "Boat J5/J6 I2C address changed, review module straps")
    gpio = {fw[n]: n for n in BOAT_GPIO if n in fw}
    require(len(gpio) == len(BOAT_GPIO), "Boat firmware GPIO constants missing or duplicated")
    crosswalk = ROOT / "Boat/docs/BOAT_R20_GPIO_RESOURCE_CROSSWALK.csv"
    with crosswalk.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == 44, "Boat crosswalk must contain 44 header positions")
    seen = set()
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
        require(b[ref].nets[pin-1] == expected, f"Boat {ref}.{pin} differs from {header} {signal}")
    require(len(seen) == 44, "Duplicate or missing Boat crosswalk positions")
    remote_fw = constants(ROOT / "Remote/source/remote_pin_assignments.h")
    for key, value in {"I2C_SDA": 8, "I2C_SCL": 9, "BUTTONS_MCP": 0x20, "RADIO_IO_MCP": 0x21,
                       "ADS1115_AXES": 0x4A, "SC18IS606_NRF": 0x28, "SC16IS750_E22": 0x48,
                       "NRF_CE_GPA": 0, "OK_GPA": 4, "E22_M0_GPIO": 0, "E22_M1_GPIO": 1,
                       "E22_AUX_GPIO": 2, "E22_NRST_GPIO": 3}.items():
        require(remote_fw.get(key) == value, f"Remote firmware {key} changed; review harness")
    # These are carrier-side pin orders. A change requires a deliberate harness review.
    contracts = ((b, "J3", ("5V_MAIN", "GND", "GNSS_TX", "GNSS_RX", "I2C_SCL", "I2C_SDA")),
                 *((b, ref, ("3V3_SENSOR", "GND", "I2C_SCL", "I2C_SDA")) for ref in ("J4", "J5", "J6")),
                 (r, "J1", ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL")),
                 (b, "J9", ("5V_MAIN", "GND")), (b, "J10", ("3V3_RF", "GND")),
                 (b, "J11", ("3V3_SENSOR", "GND")), (b, "JP1", ("5V_MAIN", "DEVKIT_5V")),
                 (b, "J7", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J9", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J13", ("GND", "SYS_5V", "3V3_RF", "5V_E22")), (r, "J14", ("SYS_5V", "GND")),
                 (r, "J10", ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN")),
                 (r, "J11", ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "E22_RX", "E22_TX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST")))
    for parts, ref, nets in contracts:
        require(parts.get(ref) is not None and parts[ref].nets == nets, f"{ref} harness contract changed")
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
    for i, axis in enumerate(("LX", "LY", "RX", "RY"), 1):
        require(r[f"R{i}"].nets == (f"JOY_{axis}", f"ADC_{axis}") and r[f"R{i}"].value == "1k",
                f"Remote {axis} series filter changed")
        require(r[f"C{i}"].nets == (f"ADC_{axis}", "GND"), f"Remote {axis} shunt filter changed")
    return errors


def distance_to_box(x, y, box):
    """Return the shortest planar distance from a point to a rectangle."""
    left, top, right, bottom = box
    return math.hypot(max(left-x, 0, x-right), max(top-y, 0, y-bottom))


def overlaps(a, b):
    """Test positive-area intersection of two axis-aligned rectangles."""
    return a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]


def audit_geometry(path, size, is_boat):
    """Inspect CAD courtyards, socket pitch and assumed screw-head clearance."""
    import pcbnew as pcb
    board = pcb.LoadBoard(str(path))
    errors = []
    bounds = board.GetBoardEdgesBoundingBox()
    actual = tuple(pcb.ToMM(v) for v in (bounds.GetLeft(), bounds.GetTop(), bounds.GetRight(), bounds.GetBottom()))
    if any(abs(a-b) > 0.06 for a, b in zip(actual, (0, 0, *size))):
        errors.append(f"Unexpected outline bounds {actual}")
    footprints = {f.GetReference(): f for f in board.GetFootprints()}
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
    print("PASS: firmware crosswalk, keyed harnesses, defaults and nominal CAD geometry")
    print("LIMIT: assumes a 6 mm screw head and reference DevKit outline; physical fit remains open")


if __name__ == "__main__":
    main()

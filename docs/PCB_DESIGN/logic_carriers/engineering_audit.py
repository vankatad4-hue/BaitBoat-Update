"""Independent connection and nominal mechanical checks for the logic carriers.

Run with KiCad Python to inspect the actual PCBs. The geometric assumptions are
provisional and cannot establish purchased-module or enclosure fit.
"""
import csv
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
    fw = constants(ROOT / "Boat/source/boat_pin_assignments.h")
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
    contracts = ((b, "J9", ("5V_MAIN", "GND")), (b, "J10", ("3V3_RF", "GND")),
                 (b, "J11", ("3V3_SENSOR", "GND")), (b, "JP1", ("5V_MAIN", "DEVKIT_5V")),
                 (b, "J7", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J9", ("3V3_RF", "GND", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN", "NRF_CE")),
                 (r, "J13", ("GND", "SYS_5V", "3V3_RF", "5V_E22")), (r, "J14", ("SYS_5V", "GND")),
                 (r, "J10", ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "NRF_SCK", "NRF_MOSI", "NRF_MISO", "NRF_CSN")),
                 (r, "J11", ("3V3_LOGIC", "GND", "I2C_SDA", "I2C_SCL", "E22_RX", "E22_TX", "E22_M0", "E22_M1", "E22_AUX", "E22_NRST")))
    for parts, ref, nets in contracts:
        require(parts.get(ref) is not None and parts[ref].nets == nets, f"{ref} harness contract changed")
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

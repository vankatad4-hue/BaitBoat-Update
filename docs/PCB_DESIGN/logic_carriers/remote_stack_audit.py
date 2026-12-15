"""Check a provisional Remote carrier placement against the R6.4 face concept.

This is a planar envelope and assumed depth study. It does not verify physical
parts, connectors, screw patterns, coax, cooling or a printable enclosure.
"""
import argparse
import ast
from dataclasses import dataclass
import math
from pathlib import Path
import re

from carrier_model import remote
from engineering_audit import distance_to_box, overlaps

HERE = Path(__file__).resolve().parent
SCAD = HERE.parents[2] / "Remote/New_Handheld_Remote/CAD/Flytec_Remote_Enclosure_R6_3.scad"
BOARD_CENTER = (0, 3)  # Candidate placement behind the display.
DISPLAY_DEPTH = 10.0  # Assumed envelope from the inside face.
CARRIER_DEPTH = (15.0, 34.6)  # Assumed 1.6 mm PCB plus 18 mm component envelope.
INNER_DEPTH = 63.5  # Nominal 66.5 mm shell less a 3 mm rear wall.
PLAN_MARGIN = 2.0  # Planning clearance only.


@dataclass(frozen=True)
class Zone:
    """An axis-aligned planning envelope in front-view millimetres."""
    name: str
    x: float
    y: float
    w: float
    h: float

    def box(self):
        """Return left, bottom, right and top coordinates."""
        return (self.x-self.w/2, self.y-self.h/2, self.x+self.w/2, self.y+self.h/2)


def separation(a, b):
    """Return the minimum planar distance between two rectangular envelopes."""
    return math.hypot(max(a[0]-b[2], b[0]-a[2], 0), max(a[1]-b[3], b[1]-a[3], 0))


def scad_parameters():
    """Read the selected face dimensions directly from the current SCAD source."""
    source = SCAD.read_text(encoding="utf-8-sig")
    def number(key):
        """Read a simple numeric assignment and reject changed source syntax."""
        match = re.search(r"\b" + key + r"\s*=\s*(-?\d+(?:\.\d+)?)\s*;", source)
        if not match:
            raise ValueError(f"Missing SCAD parameter {key}")
        return float(match.group(1))
    points = re.search(r"outline_pts\s*=\s*(\[.*?\])\s*;", source)
    if not points:
        raise ValueError("Missing SCAD outline")
    return ({k: number(k) for k in ("W", "H", "screen_y", "stick_x", "stick_y", "power_y", "power_d", "bank_x", "bank_y", "pitch_x", "pitch_y", "antenna_x", "antenna_y", "antenna_d")},
            ast.literal_eval(points.group(1)))


def inside(point, polygon):
    """Use ray crossing to test the conservative shell reference polygon."""
    x, y = point
    result = False
    for (ax, ay), (bx, by) in zip(polygon, polygon[1:] + polygon[:1]):
        if (ay > y) != (by > y) and x < (bx-ax)*(y-ay)/(by-ay)+ax:
            result = not result
    return result


def edge_distance(point, a, b):
    """Return distance to a shell polygon edge."""
    x, y = point
    dx, dy = b[0]-a[0], b[1]-a[1]
    t = max(0, min(1, ((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy)))
    return math.hypot(x-a[0]-t*dx, y-a[1]-t*dy)


def study(width, height):
    """Return findings and planning zones for a candidate board size."""
    p, raw = scad_parameters()
    polygon = [(x*p["W"]/318, y*p["H"]/206) for x, y in raw]
    board = Zone("Carrier", *BOARD_CENTER, width, height)
    display = Zone("Display", 0, p["screen_y"], 106.1, 67.8)
    obstacles = [Zone("1S4P pack", 0, -61, 84, 36),
                 Zone("Left stick", -p["stick_x"], p["stick_y"], 40, 40),
                 Zone("Right stick", p["stick_x"], p["stick_y"], 40, 40),
                 Zone("nRF radio", -123, 25, 42, 26), Zone("E22 radio", 126, 23, 26, 16)]
    errors = []
    l, b, r, t = board.box()
    # Sample the board perimeter against the unexpanded SCAD polygon. This is
    # conservative for the source's positive offset, with a 3 mm wall margin.
    for i in range(101):
        f = i/100
        for point in ((l+(r-l)*f,b), (l+(r-l)*f,t), (l,b+(t-b)*f), (r,b+(t-b)*f)):
            margin = min(edge_distance(point, a, z) for a, z in zip(polygon, polygon[1:]+polygon[:1]))
            if not inside(point, polygon) or margin < 3:
                errors.append("Carrier approaches the conservative shell boundary")
                break
        if errors:
            break
    for zone in obstacles:
        if overlaps(board.box(), zone.box()) or separation(board.box(), zone.box()) < PLAN_MARGIN:
            errors.append(f"Carrier conflicts with {zone.name} planning envelope")
    power_gap = distance_to_box(0, p["power_y"], board.box()) - p["power_d"]/2
    if power_gap < PLAN_MARGIN:
        errors.append("Carrier approaches the power-key aperture")
    if CARRIER_DEPTH[0] - DISPLAY_DEPTH < 3 or CARRIER_DEPTH[1] > INNER_DEPTH:
        errors.append("Assumed display/carrier depth stack exceeds its clearance")
    if not overlaps(board.box(), display.box()):
        errors.append("Carrier no longer overlaps the intended display stack")
    return errors, board, display, obstacles, power_gap, polygon, p


def preview(result):
    """Render the planning envelopes as an editable, labelled SVG."""
    from rf_layout_audit import remote_rf_plan
    from module_power_review import power_envelopes
    routes, errors = remote_rf_plan()
    if errors:
        raise ValueError("Invalid RF planning routes: " + "; ".join(errors))
    _, board, display, obstacles, gap, polygon, p = result
    def pt(x, y):
        """Convert front-view coordinates into SVG coordinates."""
        return (x+170, 135-y)
    def rect(zone, fill, stroke):
        """Draw one front-view planning envelope."""
        x, y = pt(zone.x-zone.w/2, zone.y+zone.h/2)
        cx, cy = pt(zone.x, zone.y)
        opacity = ' fill-opacity="0.62"' if zone.name == "Carrier" else ""
        return (f'<rect x="{x:.2f}" y="{y:.2f}" width="{zone.w}" height="{zone.h}" rx="1" '
                f'fill="{fill}"{opacity} stroke="{stroke}" stroke-width="0.7"/>'
                f'<text x="{cx}" y="{cy}" class="zone">{zone.name}</text>')
    points = " ".join(f"{pt(x,y)[0]:.2f},{pt(x,y)[1]:.2f}" for x,y in polygon)
    px, py = pt(0, p["power_y"])
    items = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 340 285" role="img" aria-label="Nominal remote carrier stack study">',
             '<style>text{font-family:Arial,sans-serif;fill:#e2ecf4}.zone{font-size:4px;text-anchor:middle;dominant-baseline:middle}.note{font-size:4px;fill:#aebdca}</style>',
             '<rect width="340" height="285" fill="#101b26"/>',
             '<text x="10" y="10" font-size="6" font-weight="bold">Remote carrier placement study</text>',
             f'<polygon points="{points}" fill="#1c2b38" stroke="#708799" stroke-width="0.8"/>']
    for route in routes.values():
        line = " ".join(f"{pt(x,y)[0]:.2f},{pt(x,y)[1]:.2f}" for x, y in route)
        items.append(f'<polyline points="{line}" fill="none" stroke="#6de5ef" stroke-width="0.9" stroke-dasharray="2,1"/>')
    items.append(rect(display, "#285681", "#77aee5"))
    items += [rect(zone, "#37495a" if "stick" in zone.name else "#654c30" if "pack" in zone.name else "#574470", "#9baabb") for zone in obstacles]
    power = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
    items += [rect(zone, "#805a32", "#e0b477") for name, zone in power.items() if name != "battery"]
    items += [rect(board, "#167e66", "#77e4bd"),
              f'<circle cx="{px}" cy="{py}" r="{p["power_d"]/2}" fill="#a7433d" stroke="#ef9d88" stroke-width="0.7"/>',
              f'<text x="{px}" y="{py}" class="zone">Power</text>',
              '<text x="10" y="245" class="note">Green overlaps the display in plan. Proposed carrier depth 15–34.6 mm.</text>',
              '<text x="10" y="252" class="note">Blue display depth 0–10 mm assumed. Verify flex, mounts and connector access.</text>',
              f'<text x="10" y="259" class="note">Power aperture gap {gap:.1f} mm. Pack and radio blocks are provisional.</text>',
              '<text x="10" y="266" class="note">Cyan dashes show assumed coax corridors. Connector positions are unknown.</text>',
              '<text x="10" y="273" class="note">Planning view only. Shell shown without SCAD outer offset.</text>', '</svg>']
    return "\n".join(items) + "\n"


def main():
    """Check the current board and optionally refresh the planning preview."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-preview", action="store_true")
    args = parser.parse_args()
    _, size, _, _ = remote()
    result = study(*size)
    if result[0]:
        raise SystemExit("\n".join(result[0]))
    target = HERE / "remote/placement_study.svg"
    if args.write_preview:
        target.write_text(preview(result), encoding="utf-8", newline="\n")
    elif not target.exists() or target.read_text(encoding="utf-8") != preview(result):
        raise SystemExit("Stale placement preview; run with --write-preview")
    print(f"PASS: {size[0]} x {size[1]} mm nominal placement; power aperture gap {result[4]:.1f} mm")
    print("LIMIT: display stacking, module envelopes and depth are assumptions; fit is unverified")


if __name__ == "__main__":
    main()

"""Check a provisional Remote carrier placement against the R6.4 face concept.

This is a planar envelope and assumed depth study. It does not verify physical
parts, connectors, screw patterns, coax, cooling or a printable enclosure.
"""
import argparse
import ast
from collections import Counter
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
    return ({k: number(k) for k in ("W", "H", "screen_y", "screen_w", "screen_h", "stick_x",
                                    "stick_y", "stick_hole", "power_y", "power_d", "bank_x", "bank_y",
                                    "pitch_x", "pitch_y", "antenna_x", "antenna_y", "antenna_d",
                                    "release_d", "collar_od", "ok_d", "button_d", "usb_w", "usb_h",
                                    "usb_z", "floor_th", "rear_h", "front_th")},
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


def controls(p):
    """Return twelve independent controls in the user-selected front view."""
    for row, left in enumerate(("Menu", "Cal", "Home", "STOP")):
        y = p["bank_y"] - row * p["pitch_y"]
        yield left, -p["bank_x"], y, p["button_d"]
        keys = (("HL", "HR"), ("KL", "KR"), ("Light", "Speed"), ("OK", "Back"))
        for col, key in enumerate(keys[row]):
            diameter = p["release_d"] if row < 2 else p["ok_d"] if key == "OK" else p["button_d"]
            yield key, p["bank_x"] + (col - .5) * p["pitch_x"], y, diameter


def assembly_issues(p, polygon, zones, source):
    """Check aperture spacing, body corners and nominal rear-wall depth."""
    issues = []
    for zone in zones:
        l, b, r, t = zone.box()
        if not all(inside(corner, polygon) for corner in ((l, b), (l, t), (r, b), (r, t))):
            issues.append(f"{zone.name} exceeds conservative shell outline")
    keys = list(controls(p))
    for i, (name, x, y, d) in enumerate(keys):
        radius = max(d, p["collar_od"] if name in ("HL", "HR", "KL", "KR") else 0) / 2
        for zone in zones:
            if distance_to_box(x, y, zone.box()) < radius + PLAN_MARGIN:
                issues.append(f"{name} approaches {zone.name}")
        for other, ox, oy, od in keys[i+1:]:
            other_r = max(od, p["collar_od"] if other in ("HL", "HR", "KL", "KR") else 0) / 2
            if math.hypot(x-ox, y-oy) < radius + other_r + PLAN_MARGIN:
                issues.append(f"{name} approaches {other}")
    # Blocks are centered at Z from the outer rear surface. Reserve the USB
    # plug height over the whole pack without claiming cable-bend clearance.
    blocks = re.findall(r"block\(([-.\d, ]+),\s*\"[^\"]+\"\);\s*// review-(?:envelope|rf): (\w+)", source)
    if {key for _, key in blocks} != {"battery", "charge", "converter", "distribution", "nrf", "e22"}:
        raise ValueError("Missing depth envelope in SCAD")
    for fields, key in blocks:
        x, y, w, h, z, depth = map(float, fields.split(","))
        if min(w, h, depth) <= 0 or z-depth/2 < p["floor_th"] or z+depth/2 > p["rear_h"]:
            issues.append(f"{key} intersects rear wall or front panel")
        if key == "battery" and z+depth/2 + PLAN_MARGIN > p["usb_z"]-p["usb_h"]/2:
            issues.append("USB opening approaches the pack in depth")
    return issues


def study(width, height):
    """Return findings and planning zones for a candidate board size."""
    p, raw = scad_parameters()
    polygon = [(x*p["W"]/318, y*p["H"]/206) for x, y in raw]
    board = Zone("Carrier", *BOARD_CENTER, width, height)
    display = Zone("Display", 0, p["screen_y"], 106.1, 67.8)
    obstacles = [Zone("1S4P pack", 0, -61, 84, 42),
                 Zone("Left stick", -p["stick_x"], p["stick_y"], 40, 40),
                 Zone("Right stick", p["stick_x"], p["stick_y"], 40, 40),
                 Zone("nRF radio", -119, 17, 42, 26), Zone("E22 radio", 126, 21, 26, 16)]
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
    if CARRIER_DEPTH[0] - DISPLAY_DEPTH < 3 or CARRIER_DEPTH[1] > p["rear_h"] - p["floor_th"]:
        errors.append("Assumed display/carrier depth stack exceeds its clearance")
    if not overlaps(board.box(), display.box()):
        errors.append("Carrier no longer overlaps the intended display stack")
    from module_power_review import power_envelopes
    source = SCAD.read_text(encoding="utf-8-sig")
    power = power_envelopes(source)
    zones = [board, display, *obstacles, *(z for key,z in power.items() if key != "battery")]
    errors.extend(assembly_issues(p, polygon, zones, source))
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
    for name, x, y, diameter in controls(p):
        cx, cy = pt(x, y)
        fill = "#993c3a" if name == "STOP" else "#264563"
        items += [f'<circle cx="{cx}" cy="{cy}" r="{diameter/2}" fill="{fill}" stroke="#b1cce0" stroke-width=".6"/>',
                  f'<text class="zone" x="{cx}" y="{cy}" style="font-size:3px">{name}</text>']
    for side in (-1, 1):
        cx, cy = pt(side*p["antenna_x"], p["antenna_y"])
        items.append(f'<circle cx="{cx}" cy="{cy}" r="{p["antenna_d"]/2}" stroke="#6de5ef" fill="#101b26"/>')
    items.append(f'<rect x="{170-p["usb_w"]/2}" y="221" width="{p["usb_w"]}" height="2" fill="#6de5ef"/>')
    items += [rect(board, "#167e66", "#77e4bd"),
              f'<circle cx="{px}" cy="{py}" r="{p["power_d"]/2}" fill="#a7433d" stroke="#ef9d88" stroke-width="0.7"/>',
              f'<text x="{px}" y="{py}" class="zone">Power</text>',
              '<text x="10" y="245" class="note">Green overlaps the display in plan. Proposed carrier depth 15–34.6 mm.</text>',
              '<text x="10" y="252" class="note">Blue display depth 0–10 mm assumed. Verify flex, mounts and connector access.</text>',
              f'<text x="10" y="259" class="note">Power aperture gap {gap:.1f} mm. Pack and radio blocks are provisional.</text>',
              '<text x="10" y="266" class="note">Cyan dashes show assumed coax corridors. Connector positions are unknown.</text>',
              '<text x="10" y="273" class="note">Planning view only. Shell shown without SCAD outer offset.</text>', '</svg>']
    return "\n".join(items) + "\n"


def closed_mesh(path, openings):
    """Verify one closed, consistently wound surface with the intended handle count."""
    points = [tuple(map(float, line.split()[1:])) for line in path.read_text().splitlines()
              if line.lstrip().startswith("vertex ")]
    if not points or len(points) % 3 or any(len(v) != 3 or not all(map(math.isfinite, v)) for v in points):
        raise ValueError(f"{path.name}: expected complete ASCII STL triangles")
    triangles = list(zip(points[::3], points[1::3], points[2::3]))
    edges = Counter()
    neighbors = {}
    for triangle in triangles:
        if len(set(triangle)) != 3:
            raise ValueError(f"{path.name}: collapsed triangle")
        for a, b in zip(triangle, triangle[1:] + triangle[:1]):
            edges[a, b] += 1
            neighbors.setdefault(a, set()).add(b)
    if any(n != 1 or edges[b, a] != 1 for (a, b), n in edges.items()):
        raise ValueError(f"{path.name}: open, inconsistent or non-manifold edge")
    seen, pending = set(), [points[0]]
    while pending:
        point = pending.pop()
        if point not in seen:
            seen.add(point)
            pending.extend(neighbors[point] - seen)
    if len(seen) != len(neighbors):
        raise ValueError(f"{path.name}: disconnected solids, check for stray key caps")
    # A single closed orientable surface has Euler characteristic 2 - 2*g.
    chi = len(seen) - len(edges)//2 + len(triangles)
    if chi != 2 - 2 * openings:
        raise ValueError(f"{path.name}: expected {openings} through openings, found {(2-chi)/2:g}")
    print(f"PASS: {path.name}, one closed surface, {openings} through openings")
    return triangles


def blocked(triangles, x, y, lower_wall=False):
    """Probe through Z, or through the negative-Y wall at a given X/Z."""
    axis = 2 if lower_wall else 1
    for a, b, c in triangles:
        if lower_wall and max(a[1], b[1], c[1]) >= -80:
            continue
        # Barycentric point-in-triangle in the projection normal to the probe.
        bx, by = b[0]-a[0], b[axis]-a[axis]
        cx, cy = c[0]-a[0], c[axis]-a[axis]
        dx, dy = x-a[0], y-a[axis]
        det = bx*cy - by*cx
        if abs(det) < 1e-10:
            continue
        u, v = (dx*cy-dy*cx)/det, (bx*dy-by*dx)/det
        if min(u, v, 1-u-v) >= -1e-8:
            return True
    return False


def verify_meshes(folder, p):
    """Probe actual exported apertures and adjacent material, including the USB side wall."""
    front = closed_mesh(folder / "Front_Panel_R6_4.stl", 16)
    rear = closed_mesh(folder / "Rear_Shell_R6_4.stl", 3)
    sticks = closed_mesh(folder / "Fit_Coupon_Joystick_R6_1.stl", 4)
    buttons = closed_mesh(folder / "Fit_Coupon_Buttons_R6_1.stl", 4)
    release = closed_mesh(folder / "Fit_Coupon_Release_Guard_R6_1.stl", 2)
    usb = closed_mesh(folder / "Fit_Coupon_USB_Screws_R6_1.stl", 13)

    def aperture(mesh, name, x, y, w, h, side=False, margin=.1):
        """Check the center and sample both sides of each nominal rim."""
        if blocked(mesh, x, y, side):
            raise ValueError(f"{name}: blocked center")
        for dx, dy, radius in ((1, 0, w/2), (-1, 0, w/2), (0, 1, h/2), (0, -1, h/2)):
            for offset, solid in ((-margin, False), (margin, True)):
                if blocked(mesh, x+dx*(radius+offset), y+dy*(radius+offset), side) != solid:
                    raise ValueError(f"{name}: unexpected edge at direction {dx}, {dy}")

    aperture(front, "Display", 0, p["screen_y"], p["screen_w"], p["screen_h"])
    aperture(front, "Power", 0, p["power_y"], p["power_d"], p["power_d"])
    for key, x, y, d in controls(p):
        # The 17.6 mm collar is the limiting bore above each 18 mm cutout.
        bore = 17.6 if key in ("HL", "HR", "KL", "KR") else d
        aperture(front, key, x, y, bore, bore)
    for side in (-1, 1):
        aperture(front, "Stick", side*p["stick_x"], p["stick_y"], p["stick_hole"], p["stick_hole"])
        aperture(rear, "Antenna", side*p["antenna_x"], p["antenna_y"], p["antenna_d"], p["antenna_d"])
    aperture(rear, "USB", 0, p["usb_z"], p["usb_w"], p["usb_h"], True)
    for i, d in enumerate((24.5, 25, 25.5, 26)):
        aperture(sticks, "Stick coupon", (i-1.5)*32, 0, d, d)
    for i, d in enumerate((13.8, 14.2, 14.6, 15)):
        aperture(buttons, "Button coupon", (i-1.5)*18, 0, d, d)
    for i, d in enumerate((17.6, 18)):
        aperture(release, "Release guard", (i-.5)*28, 0, d, d)
    for i, d in enumerate((2.8, 3, 3.2, 3.4)):
        aperture(usb, "Screw coupon", -35+i*23, -26, d, d, margin=.05)
    for i, w in enumerate((15, 15.5, 16)):
        for j, h in enumerate((8, 8.5, 9)):
            aperture(usb, "USB coupon", (i-1)*27, (j-1)*17, w, h)
    print("PASS: centers and rim samples for 16 face, 3 rear and 23 coupon openings")


def main():
    """Check the current board and optionally refresh the planning preview."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-preview", action="store_true")
    parser.add_argument("--mesh-dir", type=Path, help="Inspect OpenSCAD ASCII STL exports")
    args = parser.parse_args()
    _, size, _, _ = remote()
    result = study(*size)
    if result[0]:
        raise SystemExit("\n".join(result[0]))
    if args.mesh_dir:
        verify_meshes(args.mesh_dir, result[-1])
    target = HERE / "remote/placement_study.svg"
    if args.write_preview:
        target.write_text(preview(result), encoding="utf-8", newline="\n")
    elif not target.exists() or target.read_text(encoding="utf-8") != preview(result):
        raise SystemExit("Stale placement preview; run with --write-preview")
    print(f"PASS: {size[0]} x {size[1]} mm nominal placement; power aperture gap {result[4]:.1f} mm")
    print("LIMIT: display stacking, module envelopes and depth are assumptions; fit is unverified")


if __name__ == "__main__":
    main()

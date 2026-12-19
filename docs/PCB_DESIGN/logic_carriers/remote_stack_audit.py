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
    params = {k: number(k) for k in ("W", "H", "screen_y", "screen_w", "screen_h", "stick_x",
                                    "stick_y", "stick_hole", "power_y", "power_d", "bank_x", "bank_y",
                                    "pitch_x", "pitch_y", "antenna_x", "antenna_y", "antenna_d",
                                    "release_d", "collar_od", "ok_d", "button_d", "usb_w", "usb_h",
                                    "usb_z", "floor_th", "rear_h", "front_th", "pack_w", "pack_h",
                                    "pack_d", "pack_y", "tray_base", "tray_gap", "tray_wall", "tray_high",
                                    "ear_x", "ear_y", "strap_x", "strap_slot", "seam_x", "step_x",
                                    "seam_gap", "bar_y")}
    params["lid_points"] = ast.literal_eval(re.search(r"lid_points\s*=\s*(\[.*?\])\s*;", source)[1])
    return params, ast.literal_eval(points.group(1))


def lid_positions(p):
    """Mirror the three lid bosses from the printed shell's front-view coordinates."""
    return [(s*x, y) for s in (-1, 1) for x, y in p["lid_points"]]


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
        if key == "battery":
            expected = (0, p["pack_y"], p["pack_w"], p["pack_h"], p["floor_th"]+p["tray_base"], p["pack_d"])
            if (x, y, w, h, z-depth/2, depth) != expected:
                issues.append("Pack and cradle no longer share a footprint and seating plane")
            if z+depth/2 + PLAN_MARGIN > p["usb_z"]-p["usb_h"]/2:
                issues.append("USB opening approaches the pack in depth")
    if p["usb_z"]+p["usb_h"]/2 + PLAN_MARGIN > p["rear_h"]:
        issues.append("USB opening approaches the front rim")
    if len(set(lid_positions(p))) != 6:
        issues.append("Expected six distinct lid posts")
    for x, y in lid_positions(p):
        for zone in zones:
            if distance_to_box(x, y, zone.box()) <= 6.5:
                issues.append(f"Lid post at {x},{y} clashes with {zone.name}")
        for name, kx, ky, diameter in keys:
            if math.hypot(kx-x, ky-y) < 5 + diameter/2 + PLAN_MARGIN:
                issues.append(f"Lid post at {x},{y} approaches key {name}")
    tray_w = p["pack_w"] + 2*(p["tray_gap"]+p["tray_wall"])
    tray_h = p["pack_h"] + 2*(p["tray_gap"]+p["tray_wall"])
    if p["strap_slot"] < 12.5 or p["strap_x"] + p["strap_slot"]/2 > p["pack_w"]/2:
        issues.append("Battery strap slots do not accommodate the trial webbing")
    if p["tray_base"] - 1.5 < 2 or p["tray_gap"] < .5 or p["tray_wall"] < 1.8:
        issues.append("Cradle wall, pack allowance or strap channel is too small")
    if p["pack_y"] + tray_h/2 > -37 or p["ear_x"] - tray_w/2 < 2.5:
        issues.append("Cradle approaches support or mounting hardware")
    for s in (-1, 1):
        bar = Zone("join bar", s*p["seam_x"], p["bar_y"], 14, 52)
        if p["seam_x"]-7 < 63 or p["step_x"] < 55 or not 0 < p["seam_gap"] < .6:
            issues.append("Split geometry violates display or joint allowance")
        for name, x, y, d in keys:
            if distance_to_box(x, y, bar.box()) < max(d, p["collar_od"])/2 + 1:
                issues.append(f"Join bar approaches {name}")
        for zone in zones:
            if overlaps(zone.box(), bar.box()):
                issues.append(f"Join bar clashes with {zone.name}")
            if zone.name != "1S4P pack":
                for t in (-1, 1):
                    if distance_to_box(s*p["ear_x"], p["pack_y"]+t*p["ear_y"], zone.box()) < 3.5 + PLAN_MARGIN:
                        issues.append(f"Cradle ear approaches {zone.name}")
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
        cx, cy = pt(zone.x, zone.y + {"Display": 12, "Carrier": -8}.get(zone.name, 0))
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
    for sign in (-1, 1):
        coords = [(sign*x,y) for x,y in ((p["seam_x"], -86), (p["seam_x"], 50),
                                          (p["step_x"], 60), (p["step_x"], 79))]
        line = " ".join(f"{pt(x,y)[0]},{pt(x,y)[1]}" for x,y in coords)
        items.append(f'<polyline points="{line}" fill="none" stroke="#ffba72" stroke-dasharray="2,1"/>')
        x, y = pt(sign*p["seam_x"]-7, p["bar_y"]+26)
        items.append(f'<rect x="{x}" y="{y}" width="14" height="52" stroke="#ffba72" fill="#694728"/>')
    for x, y in lid_positions(p):
        cx, cy = pt(x, y)
        items.append(f'<circle cx="{cx}" cy="{cy}" r="5" stroke="#dbba93" fill="none"/>')
    items.append(rect(display, "#285681", "#77aee5"))
    items += [rect(zone, "#37495a" if "stick" in zone.name else "#654c30" if "pack" in zone.name else "#574470", "#9baabb") for zone in obstacles]
    power = power_envelopes(SCAD.read_text(encoding="utf-8-sig"))
    items += [rect(zone, "#805a32", "#e0b477") for name, zone in power.items() if name != "battery"]
    for name, x, y, diameter in controls(p):
        cx, cy = pt(x, y)
        fill = "#993c3a" if name == "STOP" else "#264563"
        items += [f'<circle cx="{cx}" cy="{cy}" r="{diameter/2}" fill="{fill}" stroke="#b1cce0" stroke-width=".6"/>',
                  f'<text class="zone" x="{cx}" y="{cy}" style="font-size:3px">{name}</text>']
    tw = p["pack_w"] + 2*(p["tray_gap"]+p["tray_wall"])
    th = p["pack_h"] + 2*(p["tray_gap"]+p["tray_wall"])
    x, y = pt(-tw/2, p["pack_y"]+th/2)
    items.append(f'<rect x="{x}" y="{y}" width="{tw}" height="{th}" stroke="#f6c88c" fill="none"/>')
    for side in (-1, 1):
        sx, sy = pt(side*p["strap_x"]-6, p["pack_y"]+th/2)
        items.append(f'<rect x="{sx}" y="{sy}" width="12" height="{th}" fill="#9bb5cc" opacity=".48"/>')
        for hx, hy in [(58,-23), (58,34), (p["ear_x"],p["pack_y"]-p["ear_y"]),
                       (p["ear_x"],p["pack_y"]+p["ear_y"])]:
            cx, cy = pt(side*hx, hy)
            items.append(f'<circle cx="{cx}" cy="{cy}" r="1.6" fill="#ffba72"/>')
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
              '<text x="10" y="273" class="note">Amber dashes mark the split option. Circles show lid posts. Outer offset omitted.</text>', '</svg>']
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


def check_bed(mesh, name, bed=220, border=5):
    """Reject an oversized flat export, allowing a provisional border on all sides."""
    for axis in (0, 1):
        values = [v[axis] for tri in mesh for v in tri]
        span = max(values)-min(values)
        if span > bed-2*border:
            raise ValueError(f"{name}: {span:g} mm exceeds usable bed width {bed-2*border:g}")


def verify_meshes(folder, p):
    """Probe actual exported apertures and adjacent material, including the USB side wall."""
    front = closed_mesh(folder / "Front_Panel_R6_4.stl", 26)
    rear = closed_mesh(folder / "Rear_Shell_R6_4.stl", 7)
    parts = {}
    for name, count in (("bezel", 5), ("support", 8), ("tray", 4), ("join_bar", 4),
                        ("front_left", 10), ("front_centre", 10), ("front_right", 14),
                        ("rear_left", 3), ("rear_centre", 9), ("rear_right", 3)):
        parts[name] = closed_mesh(folder / f"{name}.stl", count)
        check_bed(parts[name], name)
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

    aperture(parts["bezel"], "Viewing window", 0, p["screen_y"], 100, 62)
    for face in (front, parts["front_centre"]):
        aperture(face, "Display", 0, p["screen_y"], p["screen_w"], p["screen_h"])
        aperture(face, "Power", 0, p["power_y"], p["power_d"], p["power_d"])
    for shell in (rear, parts["rear_centre"]):
        aperture(shell, "USB", 0, p["usb_z"], p["usb_w"], p["usb_h"], True)
    for key, x, y, d in controls(p):
        # The 17.6 mm collar is the limiting bore above each 18 mm cutout.
        bore = 17.6 if key in ("HL", "HR", "KL", "KR") else d
        aperture(front, key, x, y, bore, bore)
        aperture(parts["front_left" if x < 0 else "front_right"], key, x, y, bore, bore)
    for side, wing in ((-1, "left"), (1, "right")):
        for face in (front, parts["front_"+wing]):
            aperture(face, "Stick", side*p["stick_x"], p["stick_y"], p["stick_hole"], p["stick_hole"])
            for x, y in p["lid_points"]:
                aperture(face, "Lid bolt", side*x, y, 3.4, 3.4)
        for shell in (rear, parts["rear_"+wing]):
            aperture(shell, "Antenna", side*p["antenna_x"], p["antenna_y"], p["antenna_d"], p["antenna_d"])
            # Blind pilots are open only on the post tops and closed 12 mm below.
            top, bottom = ([t for t in shell if all(abs(v[2]-z)<.001 for v in t)]
                           for z in (p["rear_h"], p["rear_h"]-12))
            for x, y in p["lid_points"]:
                aperture(top, "Lid pilot", side*x, y, 2.5, 2.5)
                if not blocked(bottom, side*x, y):
                    raise ValueError("Missing pilot floor")
        for mesh in (front, parts["front_centre"], parts["bezel"], parts["support"]):
            for y in (-23, 34):
                aperture(mesh, "Bezel bolt", side*58, y, 3.4, 3.4)
        for y in (-31, 37):
            aperture(parts["support"], "Carrier pilot", side*46.5, y, 2.5, 2.5)
        for dy in (-p["ear_y"], p["ear_y"]):
            aperture(parts["tray"], "Cradle ear", side*p["ear_x"], dy, 2.9, 2.9)
            for shell in (rear, parts["rear_centre"]):
                aperture(shell, "Cradle bolt", side*p["ear_x"], dy+p["pack_y"], 2.9, 2.9)
        for dy in (-20, 20):
            aperture(parts["join_bar"], "Bar hole", side*3.5, dy, 2.9, 2.9)
        for layer in ("front_", "rear_"):
            for sign, section in ((-1, "centre"), (1, wing)):
                mesh = parts[layer+section]
                for dy in (-20, 20):
                    aperture(mesh, "Bar bolt", side*(p["seam_x"]+sign*3.5), p["bar_y"]+dy, 2.9, 2.9)
                for x, y in ((p["seam_x"], 0), (p["step_x"], 68)):
                    edge = x + sign*p["seam_gap"]/2
                    if blocked(mesh, side*(edge-sign*.05), y) or not blocked(mesh, side*(edge+sign*.05), y):
                        raise ValueError(f"{layer}{section}: split joint allowance changed")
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
    print("PASS: full and split controls, mounting patterns, seams, 210 mm bed envelope and 23 coupon openings")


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

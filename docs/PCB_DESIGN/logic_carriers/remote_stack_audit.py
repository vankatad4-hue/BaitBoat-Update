"""Compare the R6.4 carrier and shells with the Waveshare touch model.

The reference dimensions come from STEP. Cable allowance, manufacturing
tolerances, installed hardware, RF, thermal and physical fit remain open.
"""
import argparse
import ast
import hashlib
from collections import Counter
from dataclasses import dataclass
import math
from pathlib import Path
import re

from carrier_model import remote
from engineering_audit import distance_to_box, header_geometry, housing, overlaps

HERE = Path(__file__).resolve().parent
SCAD = HERE.parents[2] / "Remote/New_Handheld_Remote/CAD/Flytec_Remote_Enclosure_R6_3.scad"
BOARD_CENTER = (0, 3)  # Candidate placement behind the display.
CARRIER_SEAT = 30.0  # From the inside face, positive towards the rear.
PCB_THICKNESS = 1.6
PLAN_MARGIN = 2.0  # Planning clearance only.
FIT_MARGIN = .5  # Minimum local plug clearance in the nominal model.
# USB-IF Type-C Compliance Document rev 2.0, Table B-1, full-featured plug.
# Projection beyond the socket and the strain relief require a real cable.
USB_WIDTH, USB_HEIGHT, USB_PROJECTION = 12.35, 6.5, 16
BOSS_ROWS = (-23, 37)
ANCHOR_ROWS = (-26, 40)
BRIDGE_PITCH = math.hypot(9, 3)

# Native axes of the Waveshare touch STEP dated 2023-12-13. Each tuple
# is xmin, ymin, zmin, xmax, ymax, zmax. Keep the vendor file outside git.
STEP_SHA256 = "d535d0e3b561c8f3d45a39f51eb2f1210d5e1d4875d104c339eb33e190a161c2"
STEP_BOUNDS = {
    "ESP32-S3-TOUCH-LCD-4_3_ASM": (-53, -36.4786, -12.1, 53.1, 31.7827, 4.8),
    "BOARD": (-52.9586, -36.4786, -3.7, 53.0586, 31.5398, -2.1),
    "TYPE_C1_ASM": (45.1461, -6.1958, -7, 52.8547, 3.3842, -2.84),
    "TYPE_C2_ASM": (45.276, 13.7736, -7, 52.9844, 23.3537, -2.84),
    "HP2_0-4PIN-00": (-52.423, -5.7378, -12.1, -47.423, 4.2622, -2.45),
    "MICRO_SD_SOCKET_PU": (-36.805, 14.0442, -5.55, -20.705, 29.0468, -3.1),
    "U9_ASM": (14.8731, 6.0035, -6.8, 32.8731, 31.5035, -3.7),
    "J5_ASM": (-51.4822, -21.6496, -8.7, -42.8492, -13.4708, -3.3),
}
BOSS_NAME = "SMTSO-M2_5-4ET"


def verify_step(path):
    """Re-extract the reviewed features using optional Open CASCADE 8 XCAF."""
    if hashlib.sha256(path.read_bytes()).hexdigest() != STEP_SHA256:
        raise ValueError("Unreviewed STEP revision. Check the touch model and feature coordinates.")
    from OCP.Bnd import Bnd_Box
    from OCP.BRepBndLib import BRepBndLib
    from OCP.collections import Sequence_TDF_Label
    from OCP.IFSelect import IFSelect_RetDone
    from OCP.STEPCAFControl import STEPCAFControl_Reader
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.TDataStd import TDataStd_Name
    from OCP.TDF import TDF_Label
    from OCP.TDocStd import TDocStd_Document
    from OCP.TopLoc import TopLoc_Location
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ShapeTool as shapes

    doc = TDocStd_Document(TCollection_ExtendedString("XCAF"))
    reader = STEPCAFControl_Reader()
    reader.SetNameMode(True)
    if reader.ReadFile(str(path)) != IFSelect_RetDone or not reader.Transfer(doc):
        raise ValueError("Cannot load reference STEP assembly")
    roots = Sequence_TDF_Label()
    XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()).GetFreeShapes(roots)
    found = {}
    bosses = []
    checked_leaves = 0

    def check_bridge(shape, key):
        """Check each leaf against the thick flange behind each boss seat.

        The narrow columns start at |X|=54.6, outside the whole board.
        For the flanges, use the rectangular bounds including rounded
        corners. Only the four mounting bosses may touch their faces.
        """
        nonlocal checked_leaves
        box = Bnd_Box()
        BRepBndLib.Add_s(shape, box, False)
        if box.IsVoid():
            return
        checked_leaves += 1
        if box.CornerMin().Z() > -7.6:
            return
        precise = Bnd_Box()
        BRepBndLib.AddOptimal_s(shape, precise, False, False)
        lo, hi = precise.CornerMin(), precise.CornerMax()
        plane = (lo.X()-.05, lo.Y()+9.47, hi.X()-.05, hi.Y()+9.47)
        if lo.Z() <= -7.699 and hi.Z() >= -11.701:
            for x in (-53.5, 53.5):
                for boss, anchor in zip(BOSS_ROWS, ANCHOR_ROWS):
                    if overlaps(plane, Zone("bridge", x, (boss+anchor)/2, 15.8, 9.8).box()):
                        raise ValueError(f"{key} intersects a mounting bridge envelope")

    def scan(item, location):
        """Resolve instance placements before comparing assembly-space extents."""
        label = item
        if shapes.IsReference_s(item):
            location = location * shapes.GetLocation_s(item)
            label = TDF_Label()
            shapes.GetReferredShape_s(item, label)
        name = TDataStd_Name()
        key = name.Get().ToExtString() if label.FindAttribute(TDataStd_Name.GetID_s(), name) else ""
        if key in STEP_BOUNDS or key == BOSS_NAME:
            box = Bnd_Box()
            BRepBndLib.AddOptimal_s(shapes.GetShape_s(label).Moved(location), box, False, False)
            values = tuple(round(v, 4) for c in (box.CornerMin(), box.CornerMax())
                           for v in (c.X(), c.Y(), c.Z()))
            if key == BOSS_NAME:
                bosses.append(values)
            elif key in found or any(abs(u-v) > .001 for u, v in zip(values, STEP_BOUNDS[key])):
                raise ValueError(f"{key}: changed or repeated feature in STEP")
            else:
                found[key] = values
        children = Sequence_TDF_Label()
        shapes.GetComponents_s(label, children)
        if not children.Length() and key != BOSS_NAME:
            check_bridge(shapes.GetShape_s(label).Moved(location), key)
        for i in range(1, children.Length()+1):
            scan(children.Value(i), location)

    for i in range(1, roots.Length()+1):
        scan(roots.Value(i), TopLoc_Location())
    expected = [(x-2.75, y-2.75, -7.7, x+2.75, y+2.75, -2.04)
                for x in (-48.95, 49.05) for y in (-32.47, 27.53)]
    if found.keys() != STEP_BOUNDS.keys() or len(bosses) != 4 or any(
            abs(u-v) > .001 for a, b in zip(sorted(bosses), expected) for u, v in zip(a, b)):
        raise ValueError("Missing or displaced touch board features")
    if not checked_leaves:
        raise ValueError("No component bounds checked in STEP")
    print(f"PASS: Waveshare STEP revision, USB-C, four-pin header, SD, U9, J5, four bosses and "
          f"{checked_leaves} non-boss component bounds against the bridge envelopes")


def plug_envelopes(width=USB_WIDTH, projection=USB_PROJECTION):
    """Reserve full width from the +X socket faces for conservative printed-part checks."""
    for port in ("TYPE_C1_ASM", "TYPE_C2_ASM"):
        bounds = STEP_BOUNDS[port]
        x = bounds[3]-.05
        y = (bounds[1]+bounds[4])/2+9.47
        depth = 4.8-(bounds[2]+bounds[5])/2
        yield Zone(port, x+projection/2, y, projection, width), depth


def bridge_gap(plug):
    """Bound the gap to both circular lands and the inclined web on the USB side."""
    box = plug.box()
    gaps = []
    for boss, anchor, side, edge in zip(BOSS_ROWS, ANCHOR_ROWS, (-1, 1), (box[1], box[3])):
        # The inboard corner closest to each row limits the perpendicular
        # distance to the web. Extending its edge past the lands is conservative.
        normal = (side*(boss-edge)*9 + 3*(box[0]-49))/BRIDGE_PITCH
        gaps.extend((normal-5.7/2, distance_to_box(49, boss, box)-3.4,
                     distance_to_box(58, anchor, box)-3.4))
    return min(gaps)


def display_fit(p, seat=CARRIER_SEAT, plug_width=USB_WIDTH, header_escape=10, *,
                plug_height=USB_HEIGHT, projection=USB_PROJECTION, seam_extra=2.5,
                header_width=6, shoulder=.75):
    """Screen the plug corridors and opposing front and rear wiring envelopes."""
    issues = []
    dims = (seat, plug_width, plug_height, projection, header_escape, header_width)
    if (not all(math.isfinite(v) and v > 0 for v in dims)
            or not math.isfinite(seam_extra) or seam_extra < 0 or not 0 <= shoulder < projection):
        raise ValueError("Invalid trial stack or plug dimension")
    x0, y0, z0, x1, y1, z1 = STEP_BOUNDS["ESP32-S3-TOUCH-LCD-4_3_ASM"]
    # Translate (0.05, -2.47, 4.8) to the glass datum (0, 7, 0).
    if p["screen_y"] != 7 or max(.05-x0, x1-.05)+.5 > p["screen_w"]/2 or (
            max(-2.47-y0, y1+2.47)+.5 > p["screen_h"]/2):
        issues.append("Display aperture or registration no longer fits the STEP")
    header = STEP_BOUNDS["HP2_0-4PIN-00"]
    header_end = z1-header[2] + header_escape
    if seat < header_end + PLAN_MARGIN:
        issues.append("Insufficient depth between Waveshare header and carrier")
    # H7 exits toward the rear, alongside the left support spine at X=-53.5.
    header_x = (header[0]+header[3])/2-.05
    if header_end+FIT_MARGIN > seat-4.55 and header_x-header_width/2 < -53.5+FIT_MARGIN:
        issues.append("H7 cable approaches the carrier support spine")
    stick = Zone("right stick", p["stick_x"], p["stick_y"], 40, 40)
    bar = Zone("front join bar", p["seam_x"], p["bar_y"], 14, 52)
    for plug, depth in plug_envelopes(plug_width, projection):
        # Both sockets are recessed relative to the overall board edge.
        # Only the mating metal may extend inboard of the assumed shoulder.
        if plug.box()[0]+shoulder < x1-.05+FIT_MARGIN:
            issues.append(f"{plug.name}: overmold shoulder approaches the display edge")
        if bridge_gap(plug) < FIT_MARGIN:
            issues.append(f"{plug.name}: plug approaches the display bridge")
        if separation(plug.box(), stick.box()) < PLAN_MARGIN:
            issues.append(f"{plug.name}: plug approaches the right stick")
        # The split bar is 3 mm thick. Reserve a 6 mm diameter for a nut
        # and a trial projection for the nut and thread behind the bar.
        near_bolt = any(distance_to_box(bar.x+dx, bar.y+dy, plug.box()) < 3+FIT_MARGIN
                        for dx in (-3.5, 3.5) for dy in (-20, 20))
        if separation(plug.box(), bar.box()) < FIT_MARGIN:
            if depth-plug_height/2 < 3+(seam_extra if near_bolt else 0)+FIT_MARGIN:
                issues.append(f"{plug.name}: plug approaches the split seam hardware")
    if p["usb_w"] < plug_width+2*FIT_MARGIN or p["usb_h"] < plug_height+2*FIT_MARGIN:
        issues.append("Lower service aperture too small for trial USB-C shell")
    # Each board connector faces the floor. Check its own mated height,
    # including a provisional straight exit before any cable bend.
    headers = [part for part in remote()[2] if housing(part)]
    gaps = {part.ref: p["rear_h"]-p["floor_th"]-seat-PCB_THICKNESS-header_geometry(part).escape_mm
            for part in headers}
    if len(gaps) != 14:
        issues.append("Recheck carrier connector inventory")
    for ref, gap in gaps.items():
        if gap < PLAN_MARGIN:
            issues.append(f"{ref} wire exit approaches the rear floor")
    return issues, gaps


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
    if p["strap_slot"] < 12+2*FIT_MARGIN or p["strap_x"] + p["strap_slot"]/2 > p["pack_w"]/2:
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
    display = Zone("Display", 0, p["screen_y"]+.122, 106.1, 68.262)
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
    errors.extend(display_fit(p)[0])
    if not overlaps(board.box(), display.box()):
        errors.append("Carrier no longer overlaps the intended display stack")
    from module_power_review import power_envelopes
    source = SCAD.read_text(encoding="utf-8-sig")
    if "block(0,3,100,75,rear_h-39.8,19.6," not in source or "display_reference();" not in source:
        errors.append("Update carrier depth and the STEP placement study")
    power = power_envelopes(source)
    zones = [board, display, *obstacles, *(z for key,z in power.items() if key != "battery")]
    errors.extend(assembly_issues(p, polygon, zones, source))
    return errors, board, display, obstacles, power_gap, polygon, p


def preview(result):
    """Render the planning envelopes as an editable, labelled SVG."""
    from rf_layout_audit import remote_rf_plan, segment_hits_box
    from module_power_review import power_envelopes
    routes, errors = remote_rf_plan()
    for key, route in routes.items():
        for plug, _ in plug_envelopes():
            if any(segment_hits_box(a, b, plug.box(), padding=2+FIT_MARGIN)
                   for a, b in zip(route, route[1:])):
                errors.append(f"{key} corridor approaches {plug.name} overmold")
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
        for hx, hy in [(p["ear_x"],p["pack_y"]-p["ear_y"]), (p["ear_x"],p["pack_y"]+p["ear_y"])]:
            cx, cy = pt(side*hx, hy)
            items.append(f'<circle cx="{cx}" cy="{cy}" r="1.6" fill="#ffba72"/>')
        cx, cy = pt(side*p["antenna_x"], p["antenna_y"])
        items.append(f'<circle cx="{cx}" cy="{cy}" r="{p["antenna_d"]/2}" stroke="#6de5ef" fill="#101b26"/>')
    items.append(f'<rect x="{170-p["usb_w"]/2}" y="221" width="{p["usb_w"]}" height="2" fill="#6de5ef"/>')
    items.append(rect(board, "#167e66", "#77e4bd"))
    for side in (-1, 1):
        for boss, anchor in zip(BOSS_ROWS, ANCHOR_ROWS):
            x, y = pt(side*49, boss)
            tx, ty = pt(side*58, anchor)
            items.append(f'<line x1="{x}" y1="{y}" x2="{tx}" y2="{ty}" stroke="#c38b54" stroke-width="5.7"/>')
            for cx, cy, r in ((x, y, 1.45), (tx, ty, 1.7)):
                items += [f'<circle cx="{cx}" cy="{cy}" r="3.4" fill="#c38b54"/>',
                          f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#101b26"/>']
    for plug, _ in plug_envelopes():
        items.append(rect(Zone(plug.name[5:7], plug.x, plug.y, plug.w, plug.h), "#782e55", "#ffa5c3"))
    items.append(rect(Zone("H7", -49.973, 8.732, 6, 10), "#782e55", "#ffa5c3"))
    items += [f'<circle cx="{px}" cy="{py}" r="{p["power_d"]/2}" fill="#a7433d" stroke="#ef9d88" stroke-width="0.7"/>',
              f'<text x="{px}" y="{py}" class="zone">Power</text>',
              '<text x="10" y="245" class="note">Green carrier at depth 30 mm. Rear wiring allowance extends to 58.1 mm.</text>',
              '<text x="10" y="252" class="note">Blue display per Waveshare STEP, 16.9 mm deep. Verify cable and antenna access.</text>',
              f'<text x="10" y="259" class="note">Power aperture gap {gap:.1f} mm. Pack and radio blocks are provisional.</text>',
              '<text x="10" y="266" class="note">Cyan dashes show assumed coax corridors. Connector positions are unknown.</text>',
              '<text x="10" y="273" class="note">Amber dashes mark the split option. Circles show lid posts. Outer offset omitted.</text>',
              '<text x="10" y="280" class="note">Pink shows C1/C2 plug and H7 cable trials. Gold bridges connect the display to the panel.</text>', '</svg>']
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
    for name, count in (("bezel", 5), ("support", 8), ("bridge", 2), ("tray", 4), ("join_bar", 4),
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
    aperture(parts["bridge"], "Waveshare M2.5", 0, 0, 2.9, 2.9)
    aperture(parts["bridge"], "Bridge bolt", BRIDGE_PITCH, 0, 3.4, 3.4)
    for x, radius in ((0, 3.4), (BRIDGE_PITCH/2, 2.85), (BRIDGE_PITCH, 3.4)):
        for sign in (-1, 1):
            if not blocked(parts["bridge"], x, sign*(radius-.05)) or blocked(
                    parts["bridge"], x, sign*(radius+.05)):
                raise ValueError("Bridge land or web width changed")
    # Check printed landing heights, not just hole pitch. Both parts
    # print rear face down, then stack between the face and the carrier.
    for part, height in (("bridge", 16.5), ("support", CARRIER_SEAT-16.5)):
        zs = [v[2] for t in parts[part] for v in t]
        if abs(min(zs)) > .001 or abs(max(zs)-height) > .001:
            raise ValueError(f"{part}: incorrect seating height")
    boss_land = [t for t in parts["bridge"] if all(abs(v[2]-4)<.001 for v in t)]
    aperture(boss_land, "Factory boss landing at depth 12.5", 0, 0, 2.9, 2.9)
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
    tray_bottom, channel = ([t for t in parts["tray"] if all(abs(v[2]-z)<.001 for v in t)]
                            for z in (0, 1.5))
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
            for y in ANCHOR_ROWS:
                aperture(mesh, "Bezel bolt", side*58, y, 3.4, 3.4)
        for y in (-31, 37):
            aperture(parts["support"], "Carrier pilot", side*46.5, y, 2.5, 2.5)
        for dy in (-p["ear_y"], p["ear_y"]):
            aperture(parts["tray"], "Cradle ear", side*p["ear_x"], dy, 2.9, 2.9)
            for shell in (rear, parts["rear_centre"]):
                aperture(shell, "Cradle bolt", side*p["ear_x"], dy+p["pack_y"], 2.9, 2.9)
        # A strap travels below the tray and returns through both wall slots.
        center = side*p["strap_x"]
        for offset in (-p["strap_slot"]/2+.1, 0, p["strap_slot"]/2-.1):
            x = center+offset
            for y in (-18, 0, 18):
                if blocked(tray_bottom, x, y) or not blocked(channel, x, y):
                    raise ValueError("Missing or blocked 1.5 mm strap channel")
            for y in (-22, 22):
                if blocked(parts["tray"], x, y):
                    raise ValueError("Blocked strap return slot")
        for sign in (-1, 1):
            if not blocked(tray_bottom, center+sign*(p["strap_slot"]/2+.1), 0):
                raise ValueError("Oversized strap channel")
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
    print("PASS: full and split controls, mounting patterns, straps, seams, 210 mm bed envelope and 23 coupon openings")


def main():
    """Check the current board and optionally refresh the planning preview."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-preview", action="store_true")
    parser.add_argument("--mesh-dir", type=Path, help="Inspect OpenSCAD ASCII STL exports")
    parser.add_argument("--waveshare-step", type=Path, help="Re-extract the original touch STEP with OCP 8")
    args = parser.parse_args()
    if args.waveshare_step:
        verify_step(args.waveshare_step)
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
    _, gaps = display_fit(result[-1])
    print(f"PASS: minimum trial USB-C bridge gap {min(bridge_gap(plug) for plug, _ in plug_envelopes()):.2f} mm")
    print(f"PASS: {len(gaps)} Remote headers, minimum rear gap {min(gaps.values()):.1f} mm after trial wire exit")
    print("LIMIT: STEP is a vendor reference. Actual parts, fasteners, wiring, bends and RF fit remain open.")


if __name__ == "__main__":
    main()

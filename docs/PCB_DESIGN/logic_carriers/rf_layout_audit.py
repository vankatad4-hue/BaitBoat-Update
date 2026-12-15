"""Inspect the actual KiCad carriers for RF reserve and power routing.

Run with KiCad Python. The reserve is a nominal rectangular planning area,
not a validated antenna keepout. No RF performance is inferred from this check.
"""
from collections import Counter, defaultdict
from pathlib import Path
import argparse
import unittest

HERE = Path(__file__).resolve().parent
BOAT_RESERVE = (59.5, 7.6, 70.0, 26.4)
POWER_NETS = {"5V_MAIN", "DEVKIT_5V", "3V3_RF", "3V3_SENSOR", "SYS_5V", "5V_E22", "3V3_LOGIC", "GND"}


def segment_hits_box(start, end, box, padding=0):
    """Test a straight segment against a rectangle expanded by padding."""
    x0, y0 = start
    dx, dy = end[0] - x0, end[1] - y0
    left, top, right, bottom = box
    lo, hi = 0.0, 1.0
    for p, q in ((-dx, x0-left+padding), (dx, right+padding-x0),
                 (-dy, y0-top+padding), (dy, bottom+padding-y0)):
        if abs(p) < 1e-12:
            if q < 0:
                return False
        elif p < 0:
            lo = max(lo, q/p)
        else:
            hi = min(hi, q/p)
        if lo > hi:
            return False
    return True


def audit_board(path, boat=False):
    """Read copper and rule areas from a PCB and return observations and errors."""
    import pcbnew as pcb
    board = pcb.LoadBoard(str(path))
    errors = []
    zones = list(board.Zones())
    copper_zones = [z for z in zones if not z.GetIsRuleArea()]
    rule_areas = [z for z in zones if z.GetIsRuleArea()]
    ground_zones = [z for z in copper_zones if z.GetNetname() == "/GND" and z.IsOnLayer(pcb.In2_Cu)]
    if len(ground_zones) != 1 or ground_zones[0].GetFilledArea() <= 0:
        errors.append("Expected one filled In2 GND pour")
    ground_area = sum(z.GetFilledArea()/1e12 for z in ground_zones)
    ground_outlines = sum(z.GetFilledPolysList(pcb.In2_Cu).OutlineCount() for z in ground_zones)
    if boat:
        def bounds(z):
            """Convert a KiCad zone bounding box to millimetres."""
            b = z.GetBoundingBox()
            return tuple(pcb.ToMM(v) for v in (b.GetLeft(), b.GetTop(), b.GetRight(), b.GetBottom()))
        matching = [z for z in rule_areas if all(abs(a-b) < 0.01 for a, b in zip(bounds(z), BOAT_RESERVE))]
        if not any(z.GetDoNotAllowTracks() and z.GetDoNotAllowVias() and z.GetDoNotAllowZoneFills()
                   for z in matching):
            errors.append("Boat nominal antenna rule area missing or weakened")
        left, top, right, bottom = BOAT_RESERVE
        for footprint in board.GetFootprints():
            for pad in footprint.Pads():
                box = pad.GetBoundingBox()
                if (pcb.ToMM(box.GetLeft()) < right and pcb.ToMM(box.GetRight()) > left and
                    pcb.ToMM(box.GetTop()) < bottom and pcb.ToMM(box.GetBottom()) > top):
                    errors.append(f"Boat pad enters nominal antenna reserve: {footprint.GetReference()}.{pad.GetNumber()}")
    stats = defaultdict(Counter)
    lengths = Counter()
    neckdowns = defaultdict(list)
    for track in board.GetTracks():
        net = track.GetNetname().lstrip("/")
        via = isinstance(track, pcb.PCB_VIA)
        width = pcb.ToMM(track.GetWidth(pcb.F_Cu) if via else track.GetWidth())
        a = (pcb.ToMM(track.GetStart().x), pcb.ToMM(track.GetStart().y))
        b = (pcb.ToMM(track.GetEnd().x), pcb.ToMM(track.GetEnd().y))
        if boat and segment_hits_box(a, b, BOAT_RESERVE, width/2):
            errors.append(f"Boat copper enters nominal antenna reserve on {net}")
        if net in POWER_NETS:
            if via:
                stats[net]["vias"] += 1
            else:
                stats[net][f"{width:.2f} mm"] += 1
                length = pcb.ToMM(track.GetLength())
                lengths[net] += length
                if width < 0.50:
                    neckdowns[net].append(length)
    return {"layers": board.GetCopperLayerCount(), "copper_zones": len(copper_zones),
            "rule_areas": len(rule_areas), "ground_area": ground_area, "ground_outlines": ground_outlines,
            "tracks": stats, "lengths": lengths, "neckdowns": neckdowns}, errors


def main():
    """Print board observations and fail if the Boat reserve contract is broken."""
    errors = []
    for key in ("boat", "remote"):
        path = HERE / key / f"{key.title()}_Logic_Carrier.kicad_pcb"
        result, findings = audit_board(path, boat=key == "boat")
        errors.extend(findings)
        print(f"{key}: {result['layers']} copper layers, {result['copper_zones']} copper zones, "
              f"{result['rule_areas']} rule areas")
        print(f"  In2 GND fill: {result['ground_area']:.1f} mm² across {result['ground_outlines']} outlines")
        for net, counts in sorted(result["tracks"].items()):
            print(f"  {net}: {dict(sorted(counts.items()))}, {result['lengths'][net]:.1f} mm total branched length")
            if net in result["neckdowns"]:
                narrow = result["neckdowns"][net]
                print(f"    Narrow segments: {sum(narrow):.2f} mm total, {max(narrow):.2f} mm longest")
    if errors:
        raise SystemExit("\n".join(sorted(set(errors))))
    print("PASS: nominal Boat reserve clear of tracks and vias")
    print("LIMIT: antenna geometry, cables, RF return paths and performance require review")


class GeometryTests(unittest.TestCase):
    """Check reserve intersection behavior without KiCad."""
    def test_intersections(self):
        box = (2, 2, 4, 4)
        self.assertTrue(segment_hits_box((0, 3), (6, 3), box))
        self.assertTrue(segment_hits_box((3, 3), (3, 3), box))
        self.assertFalse(segment_hits_box((0, 0), (1, 1), box))
        self.assertFalse(segment_hits_box((0, 1.8), (6, 1.8), box))
        self.assertTrue(segment_hits_box((0, 1.8), (6, 1.8), box, 0.25))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--test", action="store_true", help="Test geometry without KiCad")
    args = parser.parse_args()
    if args.test:
        unittest.main(argv=[__file__])
    else:
        main()

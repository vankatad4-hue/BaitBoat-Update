"""Reserve the Boat feed and widen other clear power tracks in place.

KiCad DRC and the ground-pour refill remain mandatory after using this tool.
The 0.25 mm fanouts are left unchanged. This is a geometric improvement only.
"""
import argparse
from pathlib import Path

from rf_layout_audit import POWER_NETS, segment_hits_box

HERE = Path(__file__).resolve().parent
TARGET_MM = 0.80
# Never widen the reviewed Boat feeds into the edge margin.
FIXED_FEEDS = {"5V_MAIN", "DEVKIT_5V"}
BOAT_WIDTHS = (1.00, 1.25, 1.50, 1.75, 2.00)
CLEARANCE_MM = 0.21  # Small margin over the 0.20 mm routing clearance.
EDGE_MM = 0.50
PRIORITY = ("5V_MAIN", "DEVKIT_5V", "SYS_5V", "5V_E22", "GND", "3V3_RF", "3V3_SENSOR", "3V3_LOGIC")


def boat_feed_routes(grouped):
    """Reserve J9, its two branches and the isolated rear feed in router units.

    Check pad identities and centres before reusing this geometry. The jumper
    bridges two separate nets only when fitted. Layer 3 is the rear copper.
    """
    expected = {
        "5V_MAIN": {"J9.1": (10, 72), "JP1.1": (10, 64.25), "TP2.1": (17, 66),
                    "J8.1": (34, 52), "J3.1": (4, 41.5)},
        "DEVKIT_5V": {"JP1.2": (7.46, 64.25), "J1.21": (15.67, 5.57)},
    }
    for net, positions in expected.items():
        pads = grouped.get(net, ())
        actual = {pad["ref"]: (round(pad["x"], 6), round(pad["y"], 6)) for pad in pads}
        if actual != positions or len(pads) != len(positions):
            raise ValueError(f"Review J9 routing for changed {net} pads: {actual}")
    segments = []

    def path(net, layer, start, *steps):
        """Append each segment with its endpoint and incoming width in mm."""
        x, y = start
        for nx, ny, width in steps:
            segments.append((net, layer, x, y, nx, ny, width))
            x, y = nx, ny

    # JP1.1 sits on the 2 mm spine. TP2 tees off at Y=66, J8 at the via.
    path("5V_MAIN", 3, (10, 72), (10, 57, 2), (10, 47, .5), (10, 43.5, 2),
         (6, 43.5, .8), (6, 41.5, .8), (4, 41.5, .8))
    path("5V_MAIN", 3, (17, 66), (10, 66, 2))
    path("5V_MAIN", 0, (34, 52), (29.75, 52, .8), (29.75, 50, .8),
         (14.75, 50, .8), (10, 50, .5))
    # Narrow only alongside the GNSS connector. No layer changes to J1.21.
    path("DEVKIT_5V", 3, (7.46, 64.25), (6.25, 64.25, 2), (1.6, 59.6, 2),
         (1.6, 55, 2), (1.4, 54.8, 1.5), (1.4, 39.2, 1.5), (3.1, 37.5, 1.5),
         (5.25, 37.5, 2), (8.25, 34.5, 2), (8.25, 4, 2), (10.25, 2, 2),
         (13.67, 2, 2), (15.67, 4, 2), (15.67, 5.57, 2))
    return segments, [("5V_MAIN", 10, 50)]


def widen_power_tracks(board, size):
    """Keep routes, isolation jumper and fanouts, widening clear Boat copper."""
    changed = set()
    _widen_pass(board, size, POWER_NETS - FIXED_FEEDS, .50, TARGET_MM, changed)
    if any(t.GetNetname().lstrip("/") == "5V_MAIN" for t in board.GetTracks()):
        previous = TARGET_MM
        for width in BOAT_WIDTHS:
            _widen_pass(board, size, {"GND"}, previous, width, changed)
            previous = width
    return len(changed)


def _widen_pass(board, size, allowed, initial, target, changed):
    """Try one width step and keep obstacle bounds in sync after each success."""
    import pcbnew as pcb
    layers = (pcb.F_Cu, pcb.In1_Cu, pcb.In2_Cu, pcb.B_Cu)
    tracks = list(board.GetTracks())
    items = []
    def bounds(item):
        """Return a copper item's bounding rectangle in KiCad units."""
        b = item.GetBoundingBox()
        return (b.GetLeft(), b.GetTop(), b.GetRight(), b.GetBottom())
    for item in tracks + [pad for fp in board.GetFootprints() for pad in fp.Pads()]:
        for layer in layers:
            if item.IsOnLayer(layer):
                items.append([item, layer, item.GetNetCode(), bounds(item)])
    rules = []
    for zone in board.Zones():
        if zone.GetIsRuleArea() and zone.GetDoNotAllowTracks():
            b = zone.GetBoundingBox()
            rules.append(tuple(pcb.ToMM(v) for v in (b.GetLeft(), b.GetTop(), b.GetRight(), b.GetBottom())))
    candidates = [t for t in tracks if not isinstance(t, pcb.PCB_VIA)
                  and t.GetNetname().lstrip("/") in allowed
                  and abs(pcb.ToMM(t.GetWidth()) - initial) < .001]
    def order(t):
        """Prefer the high-current rails and longer tracks in stable order."""
        return (PRIORITY.index(t.GetNetname().lstrip("/")), -t.GetLength(), int(t.GetLayer()),
                t.GetStart().x, t.GetStart().y, t.GetEnd().x, t.GetEnd().y)
    for track in sorted(candidates, key=order):
        start, end = track.GetStart(), track.GetEnd()
        a = (pcb.ToMM(start.x), pcb.ToMM(start.y))
        b = (pcb.ToMM(end.x), pcb.ToMM(end.y))
        if any(segment_hits_box(a, b, box, target/2) for box in rules):
            continue
        old_width = track.GetWidth()
        track.SetWidth(pcb.FromMM(target))
        box = bounds(track)
        margin = pcb.FromMM(EDGE_MM)
        if (box[0] < margin or box[1] < margin or box[2] > pcb.FromMM(size[0])-margin or
            box[3] > pcb.FromMM(size[1])-margin):
            track.SetWidth(old_width)
            continue
        gap = pcb.FromMM(CLEARANCE_MM)
        shape = track.GetEffectiveShape(track.GetLayer())
        collision = False
        for item, layer, net, other in items:
            if layer != track.GetLayer() or net == track.GetNetCode():
                continue
            if (box[0] > other[2]+gap or box[2] < other[0]-gap or
                box[1] > other[3]+gap or box[3] < other[1]-gap):
                continue
            if shape.Collide(item.GetEffectiveShape(layer), gap):
                collision = True
                break
        if collision:
            track.SetWidth(old_width)
            continue
        changed.add(track.m_Uuid.AsString())
        for entry in items:
            if entry[0] == track:
                entry[3] = box


def main():
    """Apply width changes to existing boards and refill their ground pours."""
    import pcbnew as pcb
    from carrier_model import boat, remote
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-existing", action="store_true", required=True)
    parser.parse_args()
    for key, factory in (("boat", boat), ("remote", remote)):
        name, size, _, _ = factory()
        path = HERE / key / f"{name}.kicad_pcb"
        board = pcb.LoadBoard(str(path))
        count = widen_power_tracks(board, size)
        pcb.ZONE_FILLER(board).Fill(board.Zones())
        pcb.SaveBoard(str(path), board)
        print(f"{key}: widened {count} tracks")


if __name__ == "__main__":
    main()

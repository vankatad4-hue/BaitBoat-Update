"""Widen clear power tracks while preserving the original routed centerlines.

KiCad DRC and the ground-pour refill remain mandatory after using this tool.
The 0.25 mm fanouts are left unchanged. This is a geometric improvement only.
"""
import argparse
from pathlib import Path

from rf_layout_audit import POWER_NETS, segment_hits_box

HERE = Path(__file__).resolve().parent
TARGET_MM = 0.80
CLEARANCE_MM = 0.21  # Small margin over the 0.20 mm routing clearance.
EDGE_MM = 0.50
PRIORITY = ("5V_MAIN", "DEVKIT_5V", "SYS_5V", "5V_E22", "GND", "3V3_RF", "3V3_SENSOR", "3V3_LOGIC")


def widen_power_tracks(board, size):
    """Widen only tracks clear of foreign copper, board edges and rule areas."""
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
                  and t.GetNetname().lstrip("/") in POWER_NETS
                  and abs(pcb.ToMM(t.GetWidth()) - .50) < .001]
    def order(t):
        """Prefer the high-current rails and longer tracks in stable order."""
        return (PRIORITY.index(t.GetNetname().lstrip("/")), -t.GetLength(), int(t.GetLayer()),
                t.GetStart().x, t.GetStart().y, t.GetEnd().x, t.GetEnd().y)
    widened = 0
    for track in sorted(candidates, key=order):
        start, end = track.GetStart(), track.GetEnd()
        a = (pcb.ToMM(start.x), pcb.ToMM(start.y))
        b = (pcb.ToMM(end.x), pcb.ToMM(end.y))
        if any(segment_hits_box(a, b, box, TARGET_MM/2) for box in rules):
            continue
        old_width = track.GetWidth()
        track.SetWidth(pcb.FromMM(TARGET_MM))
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
        widened += 1
        for entry in items:
            if entry[0] == track:
                entry[3] = box
    return widened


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

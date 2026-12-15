"""Add an In2 GND pour to the routed logic carriers using KiCad Python.

Existing signal tracks remain on In2, so the pour is interrupted and is not a
continuous reference plane. Review return paths and assembly before release.
"""
import argparse
from pathlib import Path

HERE = Path(__file__).resolve().parent


def add_ground_pour(board, size, ground):
    """Fill In2 around existing tracks, using solid PTH and thermal SMD pads."""
    import pcbnew as pcb
    if any(not zone.GetIsRuleArea() for zone in board.Zones()):
        raise ValueError("Board already has a copper zone")
    if ground is None or ground.GetNetCode() <= 0:
        raise ValueError("A valid GND net is required")
    zone = pcb.ZONE(board)
    zone.SetLayer(pcb.In2_Cu)
    zone.SetNet(ground)
    zone.SetLocalClearance(pcb.FromMM(0.25))
    zone.SetMinThickness(pcb.FromMM(0.25))
    zone.SetPadConnection(pcb.ZONE_CONNECTION_FULL)
    zone.SetThermalReliefGap(pcb.FromMM(0.30))
    zone.SetThermalReliefSpokeWidth(pcb.FromMM(0.30))
    for footprint in board.GetFootprints():
        for pad in footprint.Pads():
            if pad.GetNetCode() == ground.GetNetCode() and pad.GetAttribute() == pcb.PAD_ATTRIB_SMD:
                pad.SetLocalZoneConnection(pcb.ZONE_CONNECTION_THERMAL)
    width, height = size
    outline = zone.Outline()
    outline.NewOutline()
    for x, y in ((0.6, 0.6), (width-0.6, 0.6), (width-0.6, height-0.6), (0.6, height-0.6)):
        outline.Append(pcb.FromMM(x), pcb.FromMM(y))
    board.Add(zone)
    pcb.ZONE_FILLER(board).Fill(board.Zones())
    return zone


def main():
    """Apply the reviewed pour to existing boards only on explicit request."""
    import pcbnew as pcb
    from carrier_model import boat, remote
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write-existing", action="store_true", required=True,
                        help="Modify the checked-in boards without rerouting")
    parser.parse_args()
    for key, factory in (("boat", boat), ("remote", remote)):
        name, size, _, _ = factory()
        path = HERE / key / f"{name}.kicad_pcb"
        board = pcb.LoadBoard(str(path))
        zone = add_ground_pour(board, size, board.FindNet("/GND"))
        pcb.SaveBoard(str(path), board)
        print(f"{key}: added {zone.GetFilledArea()/1e12:.1f} mm² of In2 GND copper")


if __name__ == "__main__":
    main()

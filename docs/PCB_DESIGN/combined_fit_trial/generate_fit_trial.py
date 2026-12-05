"""Create a mechanical-only KiCad board for nominal combined-shield fit checks.

Run with KiCad's bundled Python, which provides the pcbnew module:
  <KiCad>/bin/python.exe generate_fit_trial.py

This deliberately does not create an electrical schematic or fabrication data.
The generic 38-pin Sonar board outline must be replaced with exact manufacturer
CAD before the footprint or fit can be considered verified.
"""

from pathlib import Path
import pcbnew


OUT = Path(__file__).with_name("flytec_combined_fit_trial.kicad_pcb")
MM = pcbnew.FromMM


def point(x_mm: float, y_mm: float) -> pcbnew.VECTOR2I:
    return pcbnew.VECTOR2I(MM(x_mm), MM(y_mm))


def draw_rect(board, x1, y1, x2, y2, layer, line_mm=0.15):
    shape = pcbnew.PCB_SHAPE(board)
    shape.SetShape(pcbnew.SHAPE_T_RECT)
    shape.SetStart(point(x1, y1))
    shape.SetEnd(point(x2, y2))
    shape.SetLayer(layer)
    shape.SetWidth(MM(line_mm))
    board.Add(shape)


def draw_text(board, value, x, y, height_mm=1.2, layer=pcbnew.F_SilkS):
    text = pcbnew.PCB_TEXT(board)
    text.SetText(value)
    text.SetPosition(point(x, y))
    text.SetLayer(layer)
    text.SetTextSize(point(height_mm, height_mm))
    text.SetTextThickness(MM(0.18))
    board.Add(text)


def add_devkit(board, ref, value, center_x, center_y, pin_count, usb_side):
    """Place unnetted header pads and nominal module/USB clearance drawings."""
    footprint = pcbnew.FOOTPRINT(board)
    footprint.SetReference(ref)
    footprint.SetValue(value)
    footprint.SetPosition(point(center_x, center_y))
    footprint.SetOrientationDegrees(0)
    board.Add(footprint)

    # Generic 2.54 mm socket rows; row spacing is a candidate until matched to
    # the exact DevKit CAD. Every pad is intentionally unnetted in this fit model.
    row_pitch_mm = 25.4
    pad_pitch_mm = 2.54
    first_y = -((pin_count - 1) * pad_pitch_mm) / 2.0
    row_count = 2
    for row in range(row_count):
        x = center_x + (-row_pitch_mm / 2.0 if row == 0 else row_pitch_mm / 2.0)
        for index in range(pin_count):
            pad = pcbnew.PAD(footprint)
            pad.SetNumber(str(row * pin_count + index + 1))
            pad.SetAttribute(pcbnew.PAD_ATTRIB_PTH)
            pad.SetShape(pcbnew.PAD_SHAPE_CIRCLE)
            pad.SetSize(point(1.8, 1.8))
            pad.SetDrillSize(point(0.95, 0.95))
            pad.SetLayerSet(pcbnew.LSET.AllCuMask())
            pad.SetPosition(point(x, center_y + first_y + index * pad_pitch_mm))
            footprint.Add(pad)

    # The current trial assumes the common 54.4 x 27.9 mm DevKit envelope.
    # Drawn from the board origin so the mechanical block is visible in CAD.
    x1, x2 = center_x - 13.95, center_x + 13.95
    y1, y2 = center_y - 27.2, center_y + 27.2
    draw_rect(board, x1, y1, x2, y2, pcbnew.F_Fab, 0.20)
    draw_rect(board, x1 - 1.2, y1 - 1.2, x2 + 1.2, y2 + 1.2, pcbnew.F_CrtYd, 0.15)
    draw_text(board, ref + " " + value, center_x - 12, center_y, 0.9, pcbnew.F_Fab)

    # Generic USB connector projection points outwards. Connector direction and
    # exact overhang still need the exact module revision's CAD drawing.
    if usb_side == "left":
        draw_rect(board, x1 - 6.2, center_y - 4.0, x1, center_y + 4.0, pcbnew.F_Fab, 0.20)
    else:
        draw_rect(board, x2, center_y - 4.0, x2 + 6.2, center_y + 4.0, pcbnew.F_Fab, 0.20)


def main():
    board = pcbnew.BOARD()
    board.GetDesignSettings().SetBoardThickness(MM(1.6))

    # Trial outline requested by the owner; it is not a measured hull aperture.
    draw_rect(board, 0, 0, 77, 79, pcbnew.Edge_Cuts, 0.05)
    draw_text(board, "FIT TRIAL / NOT FOR FAB", 15.0, 3.5, 1.0, pcbnew.Dwgs_User)

    # Portrait arrangement puts USB projections outward, leaving a lower band
    # and narrow right strip for the AFE, power, translator, and connectors.
    add_devkit(board, "J_BOAT", "S3 N32R16V 44P nominal", 22.75, 32.5, 22, "left")
    add_devkit(board, "J_SONAR", "Classic ESP32 38P confirmed; outline nominal", 54.25, 32.5, 19, "right")

    # The right-hand strip is reserved for AFE, power, translator and probe
    # interfaces. These boxes are mechanical keep-in placeholders, not selected
    # packages, component footprints or an electrical design.
    draw_rect(board, 3.0, 62.0, 74.0, 76.0, pcbnew.F_CrtYd, 0.20)
    draw_text(board, "AFE / POWER / CONNECTOR RESERVE", 5.0, 63.5, 0.85, pcbnew.Dwgs_User)
    draw_rect(board, 4.0, 65.0, 27.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "TUSS4470 + RX FILTER", 4.5, 69.5, 0.70, pcbnew.F_Fab)
    draw_rect(board, 29.0, 65.0, 43.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "AFE SUPPLY/GATE", 29.4, 69.5, 0.65, pcbnew.F_Fab)
    draw_rect(board, 45.0, 65.0, 58.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "1.8/3.3V SHIFT", 45.4, 69.5, 0.65, pcbnew.F_Fab)
    draw_rect(board, 60.0, 65.0, 73.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "DNI I/O", 63.0, 69.5, 0.75, pcbnew.F_Fab)

    # Clear top-side annotations for both antenna regions. The exact antenna
    # edge and minimum keepout must come from the module manufacturer's CAD.
    draw_rect(board, 35.8, 7.5, 36.8, 57.5, pcbnew.Dwgs_User, 0.15)
    draw_text(board, "ANTENNA ZONES NOT CHECKED", 7.0, 78.0, 0.85, pcbnew.Dwgs_User)

    # Check only the stated nominal rectangles. This is deterministic geometry
    # math, not a substitute for matching manufacturer CAD or checking RF zones.
    board_box = (0.0, 0.0, 77.0, 79.0)
    modules = {
        "Boat": {"body": (8.8, 5.3, 36.7, 59.7), "courtyard": (7.6, 4.1, 37.9, 60.9), "usb": (2.6, 28.5, 8.8, 36.5)},
        "Sonar": {"body": (40.3, 5.3, 68.2, 59.7), "courtyard": (39.1, 4.1, 70.6, 60.9), "usb": (68.2, 28.5, 74.4, 36.5)},
    }
    afe = (3.0, 62.0, 74.0, 76.0)

    def inside(inner, outer):
        return inner[0] >= outer[0] and inner[1] >= outer[1] and inner[2] <= outer[2] and inner[3] <= outer[3]

    def separated(a, b):
        return a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]

    assert all(inside(item[key], board_box) for item in modules.values() for key in ("body", "courtyard", "usb"))
    assert inside(afe, board_box)
    assert separated(modules["Boat"]["courtyard"], modules["Sonar"]["courtyard"])
    assert all(separated(item["courtyard"], afe) for item in modules.values())
    usb_edge_margins = (modules["Boat"]["usb"][0], board_box[2] - modules["Sonar"]["usb"][2])
    courtyard_gap = modules["Sonar"]["courtyard"][0] - modules["Boat"]["courtyard"][2]
    afe_gap = afe[1] - modules["Boat"]["courtyard"][3]

    pcbnew.SaveBoard(str(OUT), board)
    print(f"Wrote {OUT}")
    print("Nominal carrier envelope: 77 x 79 mm")
    print(f"Nominal rectangle checks: PASS; module courtyard gap={courtyard_gap:.2f} mm, AFE band gap={afe_gap:.2f} mm")
    print(f"Nominal USB edge margins: Boat={usb_edge_margins[0]:.2f} mm, Sonar={usb_edge_margins[1]:.2f} mm")
    print("Owner confirmed 38 Sonar header pins; exact manufacturer outline remains generic/unverified.")
    print("Warning: board contains no schematic, nets, selected AFE footprints or fabrication-approved geometry.")


if __name__ == "__main__":
    main()

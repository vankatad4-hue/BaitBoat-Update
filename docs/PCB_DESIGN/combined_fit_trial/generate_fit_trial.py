"""Create a mechanical-only KiCad board for nominal combined-shield fit checks.

Run with KiCad's bundled Python, which provides the pcbnew module:
  <KiCad>/bin/python.exe generate_fit_trial.py

This deliberately does not create an electrical schematic or fabrication data.
Both controller bodies use Espressif's published DevKit dimensions as references;
exact purchased-board variants, connectors and antenna clearances remain unverified.
"""

from pathlib import Path
import pcbnew


OUT = Path(__file__).with_name("flytec_combined_fit_trial.kicad_pcb")
MM = pcbnew.FromMM
HEADER_PIN_PITCH_MM = 2.54
COURTYARD_CLEARANCE_MM = 1.20
USB_PROJECTION_MM = 6.20
SONAR_USB_WIDTH_MM = 8.00
BOAT_USB_ENVELOPE_MM = 17.00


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


def add_devkit(
    board,
    ref,
    value,
    center_x,
    center_y,
    pin_count,
    usb_end,
    body_length_x_mm,
    body_width_y_mm,
    header_row_pitch_mm,
    usb_width_y_mm,
    last_pad_from_usb_end_mm,
):
    """Place unnetted header pads and nominal module/USB clearance drawings."""
    footprint = pcbnew.FOOTPRINT(board)
    footprint.SetReference(ref)
    footprint.SetValue(value)
    footprint.SetPosition(point(center_x, center_y))
    footprint.SetOrientationDegrees(0)
    board.Add(footprint)

    # Header rows run along each board's long axis. Row spacing and the final
    # pad's offset from the USB end come from each board's dimension drawing.
    # The numbered pad sequence starts at the end opposite the USB connector.
    x1, x2 = center_x - body_length_x_mm / 2.0, center_x + body_length_x_mm / 2.0
    y1, y2 = center_y - body_width_y_mm / 2.0, center_y + body_width_y_mm / 2.0
    if usb_end == "left":
        first_x = x1 + last_pad_from_usb_end_mm + (pin_count - 1) * HEADER_PIN_PITCH_MM
        pin_step_x = -HEADER_PIN_PITCH_MM
    else:
        first_x = x2 - last_pad_from_usb_end_mm - (pin_count - 1) * HEADER_PIN_PITCH_MM
        pin_step_x = HEADER_PIN_PITCH_MM
    row_count = 2
    for row in range(row_count):
        y = center_y + (
            -header_row_pitch_mm / 2.0 if row == 0 else header_row_pitch_mm / 2.0
        )
        for index in range(pin_count):
            pad = pcbnew.PAD(footprint)
            pad.SetNumber(str(row * pin_count + index + 1))
            pad.SetAttribute(pcbnew.PAD_ATTRIB_PTH)
            pad.SetShape(pcbnew.PAD_SHAPE_CIRCLE)
            pad.SetSize(point(1.8, 1.8))
            pad.SetDrillSize(point(0.95, 0.95))
            pad.SetLayerSet(pcbnew.LSET.AllCuMask())
            pad.SetPosition(
                point(first_x + index * pin_step_x, y)
            )
            footprint.Add(pad)

    # Use each module's width/length to draw its board outline and courtyard.
    body = (x1, y1, x2, y2)
    courtyard = (
        x1 - COURTYARD_CLEARANCE_MM,
        y1 - COURTYARD_CLEARANCE_MM,
        x2 + COURTYARD_CLEARANCE_MM,
        y2 + COURTYARD_CLEARANCE_MM,
    )
    draw_rect(board, *body, pcbnew.F_Fab, 0.20)
    draw_rect(board, *courtyard, pcbnew.F_CrtYd, 0.15)
    draw_text(board, ref + " " + value, center_x - 12, center_y, 0.9, pcbnew.F_Fab)

    # Show the USB plug clearance beyond the selected board end. The carrier
    # keeps that space inside its outline; exact port housing details still
    # need the purchased module's variant-specific CAD.
    if usb_end == "left":
        usb = (
            x1 - USB_PROJECTION_MM,
            center_y - usb_width_y_mm / 2.0,
            x1,
            center_y + usb_width_y_mm / 2.0,
        )
    else:
        usb = (
            x2,
            center_y - usb_width_y_mm / 2.0,
            x2 + USB_PROJECTION_MM,
            center_y + usb_width_y_mm / 2.0,
        )
    draw_rect(board, *usb, pcbnew.F_Fab, 0.20)
    return {"body": body, "courtyard": courtyard, "usb": usb}


def main():
    board = pcbnew.BOARD()
    board.GetDesignSettings().SetBoardThickness(MM(1.6))

    # Trial outline requested by the owner; it is not a measured hull aperture.
    draw_rect(board, 0, 0, 77, 79, pcbnew.Edge_Cuts, 0.05)
    draw_text(board, "FIT TRIAL / NOT FOR FAB", 15.0, 3.5, 1.0, pcbnew.Dwgs_User)

    # Both controllers use Espressif's published outline references. The USB
    # projections face away from each other; antenna clearance remains unverified.
    boat_body = (62.74, 25.40, 22.86, BOAT_USB_ENVELOPE_MM, 8.00)
    sonar_body = (48.26, 27.94, 25.40, SONAR_USB_WIDTH_MM, 1.27)
    boat_center = (38.5, 17.0)
    sonar_center = (38.5, 48.5)
    modules = {
        "Boat": add_devkit(
            board, "J_BOAT", "S3 N32R16V V1.1 ref", *boat_center,
            22, "left", *boat_body
        ),
        "Sonar": add_devkit(
            board, "J_SONAR", "ESP32-DevKitC V4 38P ref; variant TBD",
            *sonar_center, 19, "right", *sonar_body
        ),
    }

    # The lower band is reserved for AFE, power, translator and probe interfaces.
    # These boxes are keep-in placeholders, not selected components or a circuit.
    draw_rect(board, 3.0, 65.5, 74.0, 76.0, pcbnew.F_CrtYd, 0.20)
    draw_text(board, "AFE / POWER / CONNECTOR RESERVE", 5.0, 66.8, 0.85, pcbnew.Dwgs_User)
    draw_rect(board, 4.0, 68.5, 27.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "TUSS4470 + RX FILTER", 4.5, 71.0, 0.70, pcbnew.F_Fab)
    draw_rect(board, 29.0, 68.5, 43.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "AFE SUPPLY/GATE", 29.4, 71.0, 0.65, pcbnew.F_Fab)
    draw_rect(board, 45.0, 68.5, 58.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "1.8/3.3V SHIFT", 45.4, 71.0, 0.65, pcbnew.F_Fab)
    draw_rect(board, 60.0, 68.5, 73.0, 74.0, pcbnew.F_Fab, 0.20)
    draw_text(board, "DNI I/O", 63.0, 71.0, 0.75, pcbnew.F_Fab)

    # Antenna regions remain unapproved; this line only separates the two module areas.
    draw_rect(board, 7.5, 31.5, 69.5, 32.5, pcbnew.Dwgs_User, 0.15)
    draw_text(board, "ANTENNA ZONES NOT CHECKED", 7.0, 78.0, 0.85, pcbnew.Dwgs_User)

    # Check only the stated nominal rectangles. This is deterministic geometry
    # math, not a substitute for matching manufacturer CAD or checking RF zones.
    board_box = (0.0, 0.0, 77.0, 79.0)
    afe = (3.0, 65.5, 74.0, 76.0)

    def inside(inner, outer):
        return inner[0] >= outer[0] and inner[1] >= outer[1] and inner[2] <= outer[2] and inner[3] <= outer[3]

    def separated(a, b):
        return a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]

    assert all(inside(item[key], board_box) for item in modules.values() for key in ("body", "courtyard", "usb"))
    assert inside(afe, board_box)
    assert separated(modules["Boat"]["courtyard"], modules["Sonar"]["courtyard"])
    assert all(separated(item["courtyard"], afe) for item in modules.values())
    assert all(separated(item["usb"], afe) for item in modules.values())
    usb_edge_margins = (modules["Boat"]["usb"][0], board_box[2] - modules["Sonar"]["usb"][2])
    courtyard_gap = modules["Sonar"]["courtyard"][1] - modules["Boat"]["courtyard"][3]
    afe_gap = afe[1] - modules["Sonar"]["courtyard"][3]

    pcbnew.SaveBoard(str(OUT), board)
    print(f"Wrote {OUT}")
    print("Nominal carrier envelope: 77 x 79 mm")
    print(f"Nominal rectangle checks: PASS; module courtyard gap={courtyard_gap:.2f} mm, AFE band gap={afe_gap:.2f} mm")
    print(f"Nominal USB edge margins: x-min={usb_edge_margins[0]:.2f} mm, x-max={usb_edge_margins[1]:.2f} mm")
    print("Boat and Sonar use published Espressif outline references; physical variants and antenna clearances remain unverified.")
    print("Warning: board contains no schematic, nets, selected AFE footprints or fabrication-approved geometry.")


if __name__ == "__main__":
    main()

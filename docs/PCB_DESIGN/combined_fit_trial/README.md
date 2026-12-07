# Combined shield mechanical fit trial

This KiCad 10 project is a **mechanical placeholder model**, not an electrical
design or release candidate.

## Generate and check

Run the generator with KiCad's bundled Python, then use the KiCad CLI:

```powershell
& "$env:LOCALAPPDATA\Programs\KiCad\10.0\bin\python.exe" .\docs\PCB_DESIGN\combined_fit_trial\generate_fit_trial.py
& "$env:LOCALAPPDATA\Programs\KiCad\10.0\bin\kicad-cli.exe" pcb drc --output .\docs\PCB_DESIGN\combined_fit_trial\drc_report.txt .\docs\PCB_DESIGN\combined_fit_trial\flytec_combined_fit_trial.kicad_pcb
& "$env:LOCALAPPDATA\Programs\KiCad\10.0\bin\kicad-cli.exe" pcb export svg --mode-single --layers F.Fab,F.CrtYd,F.SilkS,Dwgs.User,Edge.Cuts --fit-page-to-board --page-size-mode 2 --exclude-drawing-sheet --output .\docs\PCB_DESIGN\combined_fit_trial\flytec_combined_fit_trial.svg .\docs\PCB_DESIGN\combined_fit_trial\flytec_combined_fit_trial.kicad_pcb
```

The Python generator checks its nominal module, USB, courtyard and AFE reserve
rectangles against the requested 77 × 79 mm outline. KiCad DRC checks the board
shell and unnetted header pads in this file. Because no production footprints or
schematic are present, that DRC result does **not** validate the actual module
body, connector access, mounting holes, analog clearances, antenna zones, nets,
ERC or fabrication readiness.

**Historical software-only check, 2026-12-05:** The previous 40-pin model
reported PASS for its nominal rectangles and 0 KiCad DRC violations. A later
revision changed it to 38 pads, then this update replaced the generic Sonar
body with the official Espressif DevKitC V4 dimension reference below.

## Model assumptions and blocker

- Boat uses Espressif's published ESP32-S3-DevKitC-1 V1.1 outline reference,
  62.74 × 25.40 mm, with 22 × 2 pads, 2.54 mm pitch, and 22.86 mm row spacing
  derived from 1.27 mm edge offsets. The final pad lies 8.00 mm from the USB
  end; this leaves about 1.40 mm at the opposite board end in the model.
- Sonar uses Espressif's published ESP32-DevKitC V4 board outline, 48.26 ×
  27.94 mm, with 19 × 2 header pads, 2.54 mm pitch and 25.40 mm row spacing.
  The 38-pin count was owner-confirmed. Espressif lists 4 MB ESP32-DevKitC-32E
  (PCB antenna) and -32UE (external antenna) variants; the owner's exact variant
  and genuine-vs-clone status remain unconfirmed.
- The exact Boat board revision and detailed USB connector shapes are not yet
  imported; the selected N32R16V mechanical reference is ESP32-S3-DevKitC-1
  V1.1. The published dimensions drawing is [here](https://dl.espressif.com/dl/schematics/PCB_ESP32-S3-DevKitC-1_V1.1_20220429.pdf).
- The Boat USB projection is a generic 17 × 6.2 mm envelope for its two USB
  ports; the Sonar projection is a generic 8 × 6.2 mm envelope for one port.
  These are not manufacturer connector drawings. Check access, cable insertion
  space, buttons and enclosure cutouts against the purchased boards.
- The AFE reserve is a 71 × 10.5 mm bottom band. The generator checks nominal
  courtyard and USB rectangles against it; the final TUSS circuit may need a
  larger band or board outline.
- Official references: [ESP32-DevKitC V4 guide and variant table](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html)
  and [published dimensions drawing (PDF)](https://dl.espressif.com/dl/schematics/esp32_devkitc_v4_dimensions.pdf).

**Current nominal fit checks, 2026-12-05:** The generator passes the 77 × 79 mm
rectangle checks using published outline references for both controllers:
2.43 mm between module courtyards, 1.83 mm from the Sonar courtyard to the AFE
reserve, and USB projection margins of 0.93 mm and 8.17 mm to the carrier edges.
KiCad 10.0.8 DRC reports 0 violations, 0 unconnected pads, and 0 footprint
errors. USB shapes, antenna keepouts, selected board revisions and the hull
remain unverified; DRC is not an electrical or physical fit approval.

Use the preview to decide whether to continue this 77 × 79 mm trial or enlarge
the board. It is not proof of fit inside the boat hull.

**Revalidated, 2026-12-07:** The current 38-pin generator again passed the same
nominal rectangle checks, and KiCad CLI 10.0.8 DRC again reported 0 violations,
0 unconnected pads, and 0 footprint errors. This verifies only the generated
shell and unnetted placeholder header pads; all physical fit and electrical
limitations above still apply.

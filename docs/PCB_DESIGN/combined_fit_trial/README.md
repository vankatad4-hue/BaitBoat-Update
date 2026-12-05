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

**Software-only check, 2026-12-05:** The generator reported PASS for all nominal
rectangles, a 1.20 mm module-courtyard gap, a 1.10 mm AFE-band gap, and 2.60 mm
USB edge margins. KiCad 10.0.8 CLI DRC reported 0 violations and 0 unconnected
pads on the placeholder board. This confirms only the geometry and empty model
checks; it does not validate exact module fit, electrical nets, or the hull.

## Model assumptions and blocker

- Boat DevKit is modeled as a 54.4 × 27.9 mm body with 22 × 2 header pads.
- Sonar is modeled as a 54.4 × 27.9 mm generic 40-pin clone with 20 × 2 pads.
- The classic ESP32-DevKitC V4 in Espressif's official guide has 19 pins per
  header (38 total), not 40. The user's stated 40-pin board therefore needs
  its exact maker/model CAD or product listing before its socket and keepout
  footprint can be approved.
- Both boards' precise USB projection and antenna placement remain placeholders.
- The nominal USB edge margin is 2.6 mm at both ends; a real connector opening
  and insertion clearance may require board-edge notches or a larger outline.
- The AFE reserve is a 71 × 14 mm bottom band with 1.1 mm nominal spacing from
  the module courtyard; it may be too tight for the final TUSS circuit and
  transducer connector.

Use the preview to decide whether to continue this 77 × 79 mm trial or enlarge
the board. It is not proof of fit inside the boat hull.

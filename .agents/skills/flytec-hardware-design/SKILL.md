---
name: flytec-hardware-design
description: Review Flytec GPIO, interconnect, shield, enclosure, power, and component choices against verified hardware evidence.
---

# Flytec Hardware Design

Use for GPIO assignment, connector maps, PCB shields/carriers, Sonar and Remote wiring, power switching, BOM components, and enclosure fit.

## Evidence first

- Read the master project specification and relevant electrical/PCB documents. Identify the exact board/module revision before treating a header pin, voltage level, footprint, or connector as selected.
- Label each item as owner-confirmed requirement, documented candidate, software-only reservation, or physically verified connection. A pin map or nominal 3D shell is not a measured/approved design.
- Prefer manufacturer datasheets, schematics, and exact board revision documents. Do not infer a transducer serial interface or electrical pinout from product feature claims.
- Distinguish simulated checks, compile checks, schematic review, and physical measurements. Do not report one as another.

## Current design boundaries

- The current concept combines Boat and Sonar controller hardware with the TUSS4470 front end on one carrier; Remote remains separate.
- Motor and solenoid power-driver stages are outside the module-carrier shield scope.
- Candidate GPIOs and light-driver suggestions remain unsigned until voltage, boot/reset state, routing, load current, default-off behavior, and power sequencing are checked.
- The owner confirmed 38 header pins on the 4 MB classic ESP32 Sonar board, but its exact manufacturer/revision and mechanical CAD remain unresolved. The Lucky D+T probe/monitor is also unidentified. Keep sensor decoders, RS transceivers, and production footprints unselected until exact hardware evidence exists.
- For the Remote, preserve the centered display, top joystick placement, and button layout in the latest approved concept; validate the real screen, battery, antennas, joystick clearances, fasteners, and print-bed envelope before claiming fit.

## Design output

Update the existing requirements, crosswalk, netlist, or BOM document instead of adding a milestone file. Use explicit TBD/DNI labels for unresolved circuits and parts. Never imply that an estimated online price is a purchase or that an unmeasured enclosure/shield is fabrication-ready.
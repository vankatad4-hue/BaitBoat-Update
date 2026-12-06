# Boat Revision Archive Index

This folder keeps superseded decision snapshots for traceability. The active design is described by the [project authority index](../../../../docs/PROJECT_AUTHORITY_INDEX.md), the [Boat master status](../../PROJECT_MASTER_STATUS.md), and current assembly/failsafe authorities linked there.

## Archived in the initial low-risk cleanup

- `BOAT_BOM_CANDIDATES_R1.md` — superseded candidate BOM with no active inbound references.
- `BOAT_ESP32_SONAR_COPROCESSOR_RECOMMENDATION_R1.md` — superseded purchase proposal; the later R2 snapshot is archived alongside it.
- `BOAT_ESP32_SONAR_COPROCESSOR_RECOMMENDATION_R2.md` — historical direct-wiring/Open Echo candidate; current design direction is the combined carrier and candidate netlist.
- `BOAT_LORA_HARDWARE_DECISION_R2.md` — superseded Tracker-integrated LoRa proposal; R3 is the matching EBYTE E22 decision record.
- `HARDWARE_SELECTION_VER003.md` — superseded Heltec selection snapshot; the current Boat procurement authority is linked from the Boat master status.

Do not treat archived component recommendations, GPIO candidates, costs, or dimensions as current purchasing or wiring instructions.

## Archived hardware-selection snapshots

- BOAT_HARDWARE_SELECTION_R19.md — superseded by the R20 hardware baseline and later R27 battery-sensing selection. The active authority index links the current selection.

## Archived Boat integration candidates

- BOAT_BOARD_INTEGRATION_R4.md and BOAT_HARDWARE_PIN_CONNECTIONS_R4.csv — unverified Heltec/companion-controller and GPIO candidates explicitly superseded by later hardware revisions. Retained for engineering history only.

## Archived Boat electrical design drafts

- `BOAT_ELECTRICAL_SCHEMATIC_DESIGN_R1.md`, `BOAT_ELECTRICAL_SCHEMATIC_DESIGN_R2.md`, and `BOAT_SCHEMATIC_CAPTURE_SHEETS_R2.md` — Heltec-era interface/capture drafts superseded by the current Boat baseline. They are historical only; no fabrication-ready schematic for the combined Boat + Sonar carrier is available.
## Archived R5 Boat candidate set

- `BOAT_BOARD_INTEGRATION_R5.md`, `BOAT_BOM_CANDIDATES_R5.md`, and `BOAT_HARDWARE_PIN_CONNECTIONS_R5.csv` — Heltec-era design/BOM/pin candidates superseded by later Boat baselines. Do not use for procurement or wiring.
## Archived R8 Heltec/SX1262 architecture records

- `BOAT_BOM_CANDIDATES_R8.md`, `BOAT_HARDWARE_PIN_CONNECTIONS_R8.csv`, and `BOAT_INTEGRATED_SX1262_R8.md` — superseded Heltec integrated-radio architecture. Current Boat hardware uses the R20/R27 selection; still-applicable steering and MDD20A harness records remain outside this archive.
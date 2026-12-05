# Flytec Project Authority Index

This index consolidates the current source of truth for active project decisions. Revision reports and milestone records remain historical evidence; older statements that conflict with these authorities do not describe the current design.

## Current project status

- Firmware releases remain Boat **VER014** and Remote **VER028**. Their markers are frozen; CI or source changes do not authorize a release bump.
- The active development branch is `platformio-unified-r30h20`.
- Firmware remains software-ready for compile/CI work, not physically commissioned. Keep motor, solenoid, sonar AFE and other unverified outputs gated until their respective electrical and bench acceptance steps pass.
- The current PCB direction is one combined Boat + Sonar carrier concept and one separate Remote carrier concept. The combined board has a software-generated mechanical fit trial only; it is not an electrical schematic, routed design, or fabrication-ready board.
- The Sonar ESP32 is owner-confirmed as a classic Espressif DevKitC-style board with 4 MB flash and 38 header pins. Exact 32E/32UE or clone revision, antenna variant and purchased-board dimensions remain unconfirmed.

## Active authorities

| Workstream | Current authority | What it governs |
| --- | --- | --- |
| Overall continuation | [Continuation checkpoint](CONTINUATION_CHECKPOINT_VER001.md) | Decisions, verified evidence, blockers and next work |
| Project dashboard | [Project dashboard](PROJECT_DASHBOARD.html) | Local project-management summary; not a live CI feed |
| Boat hardware and wiring | [Boat master status](../Boat/docs/PROJECT_MASTER_STATUS.md), [R30A effective assembly nets](../Boat/docs/BOAT_R30A_EFFECTIVE_ASSEMBLY_NETS.csv), [R79 failsafe](../Boat/docs/BOAT_R79_LOW_BATTERY_FAILSAFE.md) | Current candidate hardware, wiring and fail-safe behavior |
| Remote firmware and hardware | [Remote master status](../Remote/docs/PROJECT_MASTER_STATUS.md), [Remote project README](../Remote/README.md) | Remote hardware, UI and software status |
| GPIO schedule | [Project GPIO hardware assignment](GPIO_HARDWARE_ASSIGNMENT_R1.md) and endpoint pin maps linked by each master status | Candidate assignments only; unsigned pins remain gated |
| Sonar architecture | [Combined Boat + Sonar shield design](PCB_DESIGN/FLYTEC_BOAT_SONAR_COMBINED_SHIELD_R1.md), [candidate netlist](PCB_DESIGN/SONAR_SHIELD_NETLIST_R1.csv), [fit trial](PCB_DESIGN/combined_fit_trial/README.md) | Current concept, modeled geometry and explicit unresolved design gates |
| General carrier requirements | [Carrier PCB requirements](BOAT_REMOTE_MODULE_CARRIER_PCB_REQUIREMENTS_R1.md) | Combined Boat + Sonar and separate Remote board boundaries |
| Map integration | Remote `docs/ONLINE_OFFLINE_MAP_POLICY_VER029.md`, `docs/OFFLINE_MAP_STORAGE.md`, and `source/map_renderer.cpp` | Online request limits, offline cache, attribution and renderer behavior |
| Software revisions | [Project revision and updates](../PROJECT_REVISION_AND_UPDATES.md) | Chronological changes without release-marker bumps |

## Archive and consolidation policy

- Keep one current authority per decision area and link to it from this index and the endpoint master status files.
- Move a document into the relevant `archive/revisions/` folder only when its decision is superseded and it has no active implementation role. Update inbound links before moving it; keep historical records and CI evidence intact.
- Do not archive source, tools, CAD reference blocks, or hardware procedures merely because their filenames contain an old revision. Check code/build/test references and preserve any still-useful circuit, safety, procurement or acceptance details.
- Prefer merging current guidance into an existing authority over creating another milestone document. Record each consolidation here and in the project revision log.

## Known obsolete-document cleanup

The initial archive batch is indexed in the [Boat revision archive](../Boat/docs/archive/revisions/README.md), [Remote revision archive](../Remote/docs/archive/revisions/README.md), and [project revision archive](archive/revisions/README.md). Additional documents require inbound-link and active-use review before relocation.

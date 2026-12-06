# Remote Revision Archive Index

This folder preserves superseded radio and firmware design snapshots. Use the [current project authority index](../../../../docs/PROJECT_AUTHORITY_INDEX.md) and [Remote master status](../../PROJECT_MASTER_STATUS.md) for active decisions.

## Archived in the initial low-risk cleanup

- `DUAL_RADIO_PROTOCOL_FIRMWARE_SPEC_R2.md` — superseded Tracker SX1262 pairing assumptions; R3 is current.
- `REMOTE_BOAT_DUAL_RADIO_REDUNDANCY_R1.md` and `REMOTE_BOAT_DUAL_RADIO_REDUNDANCY_R2.md` — superseded radio pairing snapshots; R3 is current.
- `MAP_SOURCE_UI_MILESTONE_VER029.md` — historical map-source UI proposal from when ONLINE still referred to an unimplemented Google-provider scaffold. Current OSM source/cache/rendering status is recorded in the Remote master status and project map checkpoint.
- `GOOGLE_MAP_TILES_ONLINE_INTEGRATION_VER029.md` and `GOOGLE_MAP_RENDERER_PHASE1_CONTRACT_VER029_7.md` — superseded Google-only design/contract; OSM standard raster is the selected online path.
- `OFFLINE_MAP_RENDERER_VER028.md` — historical renderer implementation snapshot; current ONLINE/AUTO/OFFLINE and map-renderer status lives in the Remote master status/map checkpoint.
- `MISSION_NVS_TEST_PLAN_VER026.md` and `MISSION_NVS_TEST_PLAN_VER027.md` — superseded by `MISSION_SD_STORAGE_TEST_PLAN_VER028.md`, which covers current SD-backed mission records and NVS recovery behavior.

These records are historical evidence. Do not use their old module power, channel, timing or pairing suggestions as current configuration.

---
name: flytec-map-integration
description: Continue the Flytec Remote online, cached, and offline map renderer while preserving tile-provider and display constraints.
---

# Flytec Map Integration

Use for Remote map sources, OSM tile requests, online cache, offline pack generation, renderer behavior, GPS/heading overlays, or phone-hotspot support.

## Current architecture

Read docs/MAP_CONTINUATION_CHECKPOINT_VER001.md and the map-source, online tile client, cache, decode, and renderer code before editing. The Remote supports OSM standard raster tiles, a bounded HTTPS request path, PSRAM PNG decoding, SD cache, attribution, and ONLINE/AUTO/OFFLINE selection. AUTO may show a covered offline tile while its online replacement loads.

## Provider and resource limits

- Keep online requests limited to tiles needed for the visible viewport. Do not add bulk-area download or background prefetch to the device.
- Preserve visible attribution whenever online imagery is displayed. Keep the identifying User-Agent, HTTPS endpoint restrictions, certificate validation, bounded response size/time, and cache-control behavior.
- Follow the current OpenStreetMap tile usage policy and recheck it before materially changing request volume, caching, or provider behavior: https://operations.osmfoundation.org/policies/tiles/
- Treat offline map-pack creation as a separate user-supplied desktop workflow; document data provenance and attribution for the selected source.
- Avoid blocking LVGL and SD work in network/decode workers. Attach completed image buffers and UI state on the established LVGL thread.

## Acceptance

Host policy tests and target compilation do not validate hotspot connectivity, GPS UTC, TLS on the device, SD failures, PSRAM headroom, real tile responses, or display quality. Report those as device acceptance items. Do not change source-selection semantics or fallback policy without updating the map checkpoint.
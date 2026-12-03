# Flytec map source catalogue — ver001

This catalogue separates desktop-prepared offline packs from live online tile
services. Standard OSM raster tiles are used only for the current Remote's
viewport-driven online display; they are not an offline-pack source. Recheck
the linked provider terms before future changes because service policies may
change.

## Approved for the desktop offline-pack workflow

| Source | Input | Licence and attribution | Flytec workflow |
| --- | --- | --- | --- |
| Geofabrik OpenStreetMap regional extracts | `.osm.pbf` | Open Database License 1.0; display `© OpenStreetMap contributors | ODbL 1.0 | openstreetmap.org/copyright` and retain the [OSM copyright page](https://www.openstreetmap.org/copyright) in the manifest. | Download a suitable regional extract, render a selected area locally with the QGIS tool, then use the area exporter. Pack type is `osm-pbf-rendered`. |

Geofabrik publishes free regional OpenStreetMap-derived downloads and states
that the public download data is under ODbL 1.0. Most extracts update daily,
but the pack build timestamp is not a statement of the exact source-data
freshness. See [Geofabrik download information](https://www.geofabrik.de/data/download.html)
and [OSM attribution guidance](https://osmfoundation.org/wiki/Attribution_Guidelines).

## Not approved for offline-pack generation

| Source | Permitted use in this project | Restriction |
| --- | --- | --- |
| `tile.openstreetmap.org` standard raster tiles | Live viewport-only display in Remote; not an offline-pack source. The client uses an identifying User-Agent, visible attribution, HTTPS, and response-cache policy. | Do not bulk-download, prefetch, or use this service to create SD/offline packs. The OSM Foundation provides no SLA for this tile service. |

See the current [OSM tile usage policy](https://operations.osmfoundation.org/policies/tiles/).
Remote's ONLINE mode uses this service for visible tiles only. AUTO falls back
to SD when hotspot, valid GPS UTC, internet reachability, or the online worker
is unavailable. Device-level network, cache, memory, and rendering acceptance
is still open.

## Pack metadata contract

The desktop exporters write `provider`, `attribution`, `licence_url`,
`source_type`, `pack_created_utc`, bounds, zoom levels and tile counts. For OSM
PBF renders, the exporter requires an OpenStreetMap credit, an ODbL mention, and
an HTTPS URL on `openstreetmap.org/copyright`. The timestamp records pack build
time, not the source extract's update date.

## Online-source review — 2026-11-30

**Current implementation status — 2026-12-03:** the Remote now has an
asynchronous OSM HTTPS client, visible-viewport tile scheduling, PSRAM PNG
decoding to RGB565, persistent SD cache policy, and visible OSM attribution.
The selectable AUTO/ONLINE/OFFLINE source mode is connected to that renderer.
ONLINE is gated on Wi-Fi, valid GPS UTC for TLS, a successful internet probe,
and running client/decoder workers. A tile is persisted only after full PNG
decode/CRC validation. These source/build checks do not replace device testing
with the phone hotspot, PSRAM, SD card, and display.

- OpenStreetMap standard raster tiles at `https://tile.openstreetmap.org/{z}/{x}/{y}.png` are a no-API-key option for tiles the user is viewing. The Remote must identify itself with a stable application User-Agent, show visible attribution, honor cache headers (or retain each tile for at least seven days when it cannot interpret them), and avoid bulk download or prefetch. The official [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/) is authoritative and may change.
- OpenFreeMap's public service is free and requires no registration or API key, but it serves vector tiles and styles, not raster tiles. It is not a drop-in source for the current Remote renderer, which accepts 256×256 RGB565 tiles. A native vector renderer would need to consume MapLibre style JSON, protobuf vector tiles, glyphs and sprites. See the [official OpenFreeMap service page](https://openfreemap.org/) and [official repository limitations](https://github.com/hyperknot/openfreemap/blob/main/README.md).
- Thunderforest currently advertises a free Hobby plan with 150,000 tile requests/month, but needs an account/API key. It remains an alternative if the owner chooses provider-key handling; the key must not be embedded in the source tree. See [Thunderforest pricing](https://www.thunderforest.com/pricing/) and its [terms](https://www.thunderforest.com/terms/).
- **Decision for current software:** do not enable online mode yet. The current renderer has no online raster fetcher, application User-Agent, persistent online cache, conditional request handling, or PNG decoder. A safe next implementation is an asynchronous currently-visible-tile client for OSM raster with persistent cache and attribution; it must never prefetch offline areas. Hotspot association and the generic HTTPS reachability probe alone do not satisfy these map-provider requirements.

## Online OSM implementation order

The following sequence keeps the current map renderer and offline SD path safe
while online support is built. It is an implementation plan; none of these
steps enables ONLINE rendering by itself.

1. Extend `Remote/source/online_tile_request.h` into a bounded request interface
   that accepts only tiles calculated for the current viewport. The first
   increment now validates XYZ coordinates against the renderer's zoom limit
   and builds the exact standard HTTPS URL with a stable application
   User-Agent; it does not perform network I/O. Add finite connect/read
   timeouts and no default `no-cache` request header in the transport adapter.
2. Keep DNS/TLS/HTTP work outside the LVGL/control loop. Return one compressed
   tile plus its response headers at a time in bounded PSRAM storage; discard
   replies whose viewport generation is no longer current.
3. Parse the cache headers with `online_tile_cache_policy.h`, persist only
   user-viewed tiles, and issue conditional requests after expiry. Preserve
   `no-store`, `no-cache`, `must-revalidate`, and server `Age` semantics.
4. Serialize SD access with the existing offline reader. The current
   `offlineMap_stepTile()` reads from SD in the renderer loop, so an online
   cache writer must write bounded chunks there (or use a shared SD lock added
   to every SD user) rather than writing concurrently from the HTTP task.
5. Add and target-compile a PNG decoder, convert one tile at a time into the
   renderer's RGB565 format, show visible OSM attribution, and handle decode,
   TLS, HTTP, quota, and hotspot failures without blocking controls.
6. Enable `mapSource_onlineAvailable()` only after host regressions, Remote
   firmware build, OSM-policy review, and on-device hotspot/map acceptance.

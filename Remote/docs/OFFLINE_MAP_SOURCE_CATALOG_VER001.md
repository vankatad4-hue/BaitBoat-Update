# Flytec map source catalogue — ver001

This catalogue separates data that can be prepared for offline use from online
tile services. Recheck the linked provider terms before each new integration;
service policies may change. The boat firmware does not download data from the
sources listed here.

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
| `tile.openstreetmap.org` standard raster tiles | Not integrated. A future online viewer would need a clear application User-Agent, visible attribution, compliant HTTP caching, and request rates that respect the service. | Do not bulk-download, prefetch, or use this service to create SD/offline packs. The OSM Foundation provides no SLA for this tile service. |

See the current [OSM tile usage policy](https://operations.osmfoundation.org/policies/tiles/).
The Remote does not currently meet the online client requirements, so ONLINE
continues to report unavailable and AUTO uses only a verified SD pack.

## Pack metadata contract

The desktop exporters write `provider`, `attribution`, `licence_url`,
`source_type`, `pack_created_utc`, bounds, zoom levels and tile counts. For OSM
PBF renders, the exporter requires an OpenStreetMap credit, an ODbL mention, and
an HTTPS URL on `openstreetmap.org/copyright`. The timestamp records pack build
time, not the source extract's update date.

## Online-source review — 2026-11-30

- OpenStreetMap standard raster tiles at `https://tile.openstreetmap.org/{z}/{x}/{y}.png` are a no-API-key option for tiles the user is viewing. The Remote must identify itself with a stable application User-Agent, show visible attribution, honor cache headers (or retain each tile for at least seven days when it cannot interpret them), and avoid bulk download or prefetch. The official [OSM Tile Usage Policy](https://operations.osmfoundation.org/policies/tiles/) is authoritative and may change.
- OpenFreeMap's public service is free and requires no registration or API key, but it serves vector tiles and styles, not raster tiles. It is not a drop-in source for the current Remote renderer, which accepts 256×256 RGB565 tiles. A native vector renderer would need to consume MapLibre style JSON, protobuf vector tiles, glyphs and sprites. See the [official OpenFreeMap service page](https://openfreemap.org/) and [official repository limitations](https://github.com/hyperknot/openfreemap/blob/main/README.md).
- Thunderforest currently advertises a free Hobby plan with 150,000 tile requests/month, but needs an account/API key. It remains an alternative if the owner chooses provider-key handling; the key must not be embedded in the source tree. See [Thunderforest pricing](https://www.thunderforest.com/pricing/) and its [terms](https://www.thunderforest.com/terms/).
- **Decision for current software:** do not enable online mode yet. The current renderer has no online raster fetcher, application User-Agent, persistent online cache, conditional request handling, or PNG decoder. A safe next implementation is an asynchronous currently-visible-tile client for OSM raster with persistent cache and attribution; it must never prefetch offline areas. Hotspot association and the generic HTTPS reachability probe alone do not satisfy these map-provider requirements.

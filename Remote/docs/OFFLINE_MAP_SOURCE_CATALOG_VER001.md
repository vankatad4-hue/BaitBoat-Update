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

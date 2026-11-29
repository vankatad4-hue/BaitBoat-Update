# Build a Flytec offline map from local OpenStreetMap data

This workflow uses an OpenStreetMap `.osm.pbf` extract, QGIS and the existing
MBTiles pack converter. It performs no tile downloads. Obtain a suitable extract
from [Geofabrik](https://download.geofabrik.de/) or another source whose terms
allow the intended use; a smaller extract reduces QGIS import/render time.

OpenStreetMap data is under the [Open Database License](https://www.openstreetmap.org/copyright).
Keep the attribution visible and retain the licence link in the imported pack.
Do not build offline packs by bulk-fetching `tile.openstreetmap.org` raster
tiles; that service's [usage policy](https://operations.osmfoundation.org/policies/tiles/)
prohibits prefetching and offline use.
The project's [map source catalogue](OFFLINE_MAP_SOURCE_CATALOG_VER001.md)
summarizes the approved offline source and the standard tile-service boundary.

## Requirements

- QGIS Desktop 3.44 or later, with its standard GDAL OSM driver and native
  processing provider available.
- Python 3 with Pillow for the final MBTiles-to-Flytec conversion. Install
  Pillow in that Python environment with `python -m pip install Pillow`.
- A local `.osm.pbf` file covering the selected lake/area. QGIS/GDAL may take a
  while to read larger regional extracts.

## Render a local raster MBTiles file

Before starting QGIS, set the input file, output filename, centre and map size
in PowerShell. Replace the sample coordinates with the desired map centre. Use
a contiguous zoom sequence: QGIS renders every zoom from the minimum through
the maximum. Choose a new `.mbtiles` output path for each render; the script
refuses to overwrite an existing file or the PBF source. It uses the firmware
area planner and rejects plans above 6,000 tiles.

```powershell
$env:FLYTEC_OSM_PBF = 'D:\maps\region-latest.osm.pbf'
$env:FLYTEC_MBTILES_OUT = 'D:\maps\lake.mbtiles'
$env:FLYTEC_OSM_LAT = '47.000000'
$env:FLYTEC_OSM_LON = '27.000000'
$env:FLYTEC_OSM_SIDE_M = '1000'
$env:FLYTEC_OSM_ZOOMS = '14,15,16,17'
```

Launch QGIS from that same PowerShell session so it inherits the settings. In
QGIS, open the Python Console (`Ctrl+Alt+P`) and run the following, changing
the repository path if needed:

```python
from pathlib import Path
p = Path(r'C:\Users\vanka\Documents\Codex\BaitBoat-Update\Remote\tools\osm_pbf_to_mbtiles.py')
__file__ = str(p)  # lets the script import the adjacent map_area_planner.py
exec(compile(p.read_text(encoding='utf-8'), str(p), 'exec'))
```

The script loads the PBF's polygon and line layers, applies a simple water,
vegetation, road and waterway style, then invokes QGIS' `native:tilesxyzmbtiles`
algorithm. It writes only the selected area to the output MBTiles and adds that
file as a raster preview layer in the current project. If QGIS/GDAL
cannot open the PBF layers or the native algorithm fails, it stops and reports
the error instead of producing a pack. Inspect the generated map in QGIS before
conversion; this basic cartographic style is intended as a functional starting
point for lake navigation, not a replacement for a detailed commercial style.

## Convert to the firmware SD pack

Run the area exporter from the repository root using the same centre, side and
zoom settings. It selects exactly the tiles planned for the requested area and
writes RGB565 tiles, a coverage index and manifest. If QGIS left any planned
tile out, the manifest is marked incomplete and Map Manager will reject it.

```powershell
python Remote/tools/mbtiles_area_export.py `
  'D:\maps\lake.mbtiles' `
  'D:\maps\flytec-pack' `
  --style street `
  --lat $env:FLYTEC_OSM_LAT `
  --lon $env:FLYTEC_OSM_LON `
  --side-m $env:FLYTEC_OSM_SIDE_M `
  --zooms $env:FLYTEC_OSM_ZOOMS `
  --source-type osm-pbf-rendered `
  --provider 'OpenStreetMap (Geofabrik ODbL extract)' `
  --attribution '© OpenStreetMap contributors | ODbL 1.0 | openstreetmap.org/copyright' `
  --licence-url 'https://www.openstreetmap.org/copyright'
```

Copy the contents of `D:\maps\flytec-pack\maps\` into the Remote SD card's
`/map-import/` directory only when `maps/manifest.txt` says
`pack_complete=true`. Then import and verify the staged pack in Map Manager.
For an incomplete pack, check the area export's missing-tile count and review
the QGIS extent before trying again. Keep the source PBF and MBTiles file until
the SD pack has been checked.

The map displays `© OpenStreetMap contributors | ODbL 1.0 |
openstreetmap.org/copyright`; the manifest also retains the full copyright URL.
It records `source_type=osm-pbf-rendered` and `pack_created_utc` in ISO-8601
UTC. The timestamp is when this pack was built, not the update date of the OSM
source extract. The exporter rejects an OSM source type if its attribution omits
OpenStreetMap or ODbL, or if its licence URL omits the OSM copyright page.

## Limits

- The PBF-to-MBTiles step runs in desktop QGIS, not on the Remote ESP32.
- QGIS/GDAL reads the local PBF; a large regional extract may be slow and may
  need more memory than the final selected area suggests.
- The generated map is a basic raster style. It contains the OSM features
  available in the PBF and does not add bathymetry or sonar data.
- The desktop path was exercised with QGIS 3.44.15 LTR and a small Geofabrik
  Monaco PBF extract. It rendered and exported a complete 47-tile pack with no
  missing tiles. This validates the desktop pipeline only; inspect the map for
  the actual fishing area and verify the pack on the Remote SD card before
  relying on it on the water.


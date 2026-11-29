#!/usr/bin/env python3
"""Render a local OSM PBF area to raster MBTiles inside the QGIS Python Console.

This script does not download map data. Set the FLYTEC_OSM_* environment
variables in the operating system before launching QGIS, then run this script
from QGIS' Python Console. Use mbtiles_area_export.py to verify planned coverage
and write the firmware pack; missing area tiles remain marked incomplete.
"""
import os
import sqlite3
import sys
from pathlib import Path

from qgis.core import (
    QgsApplication,
    QgsCoordinateReferenceSystem,
    QgsCoordinateTransform,
    QgsProject,
    QgsRasterLayer,
    QgsRectangle,
    QgsRuleBasedRenderer,
    QgsVectorLayer,
)
from qgis.PyQt.QtGui import QColor


SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
from map_area_planner import build_plan  # noqa: E402


def required_env(name):
    """Read a required environment setting and report a useful setup error."""
    value = os.environ.get(name, "").strip()
    if not value:
        raise ValueError(f"Set environment variable {name} before running this script")
    return value


def add_rule(root, layer, label, expression, symbol_properties):
    """Attach one filtered symbol rule to a rule-based OSM layer renderer."""
    symbol = layer.renderer().symbol().clone()
    symbol_layer = symbol.symbolLayer(0)
    for key, value in symbol_properties.items():
        # QGIS symbol layers expose typed setters, not the generic setProperty
        # method used by renderer properties. Keep fill and line styling explicit
        # so this also works with the supported QGIS 3.44 LTR API.
        if key == "color":
            symbol_layer.setFillColor(QColor(value))
        elif key == "outline_color":
            symbol_layer.setStrokeColor(QColor(value))
        elif key == "outline_width":
            symbol_layer.setStrokeWidth(float(value))
        elif key == "line_color":
            symbol_layer.setColor(QColor(value))
        elif key == "line_width":
            symbol_layer.setWidth(float(value))
        else:
            raise ValueError(f"Unsupported QGIS symbol style property: {key}")
    rule = QgsRuleBasedRenderer.Rule(symbol)
    rule.setLabel(label)
    rule.setFilterExpression(expression)
    root.appendChild(rule)


def style_areas(layer):
    """Style water, vegetation and buildings for a legible lake map."""
    base = QgsRuleBasedRenderer.Rule(None)
    add_rule(base, layer, "Water", "\"natural\" = 'water' OR \"water\" IS NOT NULL OR \"waterway\" = 'riverbank'",
             {"color": "#8fbdd1", "outline_color": "#75a9c0", "outline_width": "0.15"})
    add_rule(base, layer, "Vegetation", "\"landuse\" IN ('forest','grass','meadow','farmland','orchard','grassland') OR \"natural\" IN ('wood','wetland') OR \"leisure\" = 'park'",
             {"color": "#d3e1c5", "outline_color": "#b6c9a5", "outline_width": "0.10"})
    add_rule(base, layer, "Buildings", "\"building\" IS NOT NULL AND \"building\" <> 'no'",
             {"color": "#ddd7cf", "outline_color": "#c1b8ad", "outline_width": "0.10"})
    layer.setRenderer(QgsRuleBasedRenderer(base))


def style_lines(layer):
    """Draw waterways and roads above polygon layers."""
    base = QgsRuleBasedRenderer.Rule(None)
    add_rule(base, layer, "Rivers and canals", "\"waterway\" IN ('river','canal')",
             {"line_color": "#68a8c1", "line_width": "0.65"})
    add_rule(base, layer, "Streams", "\"waterway\" IN ('stream','ditch','drain')",
             {"line_color": "#83b9cb", "line_width": "0.35"})
    add_rule(base, layer, "Main roads", "\"highway\" IN ('motorway','trunk','primary','secondary')",
             {"line_color": "#d7a85e", "line_width": "0.50"})
    add_rule(base, layer, "Local roads", "\"highway\" IN ('tertiary','unclassified','residential','service','track')",
             {"line_color": "#f7f4ed", "line_width": "0.32"})
    layer.setRenderer(QgsRuleBasedRenderer(base))


def run():
    """Load an OSM PBF, render a bounded raster tile set and save local MBTiles."""
    pbf = Path(required_env("FLYTEC_OSM_PBF")).expanduser().resolve()
    output = Path(required_env("FLYTEC_MBTILES_OUT")).expanduser().resolve()
    if not pbf.is_file() or pbf.suffix.lower() != ".pbf":
        raise ValueError(f"FLYTEC_OSM_PBF must point to an existing .pbf file: {pbf}")
    if output.suffix.lower() != ".mbtiles":
        raise ValueError(f"FLYTEC_MBTILES_OUT must use the .mbtiles extension: {output}")
    if output == pbf:
        raise ValueError("The MBTiles output path cannot be the input PBF path")
    if output.exists():
        raise FileExistsError(f"Refusing to overwrite existing MBTiles output: {output}")

    lat = float(required_env("FLYTEC_OSM_LAT"))
    lon = float(required_env("FLYTEC_OSM_LON"))
    side_m = float(os.environ.get("FLYTEC_OSM_SIDE_M", "1000"))
    zooms = [int(part.strip()) for part in required_env("FLYTEC_OSM_ZOOMS").split(",") if part.strip()]
    if not zooms or sorted(set(zooms)) != list(range(min(zooms), max(zooms) + 1)):
        raise ValueError("QGIS renders every zoom between min and max; provide a contiguous zoom range")
    # Reuse the firmware's area planner to enforce the pack's 6,000-tile cap.
    plan = build_plan(lat, lon, side_m, zooms, "OpenStreetMap (local PBF)",
                      "© OpenStreetMap contributors", "https://www.openstreetmap.org/copyright")
    output.parent.mkdir(parents=True, exist_ok=True)

    project = QgsProject.instance()
    project.clear()
    crs_wgs84 = QgsCoordinateReferenceSystem("EPSG:4326")
    crs_mercator = QgsCoordinateReferenceSystem("EPSG:3857")
    project.setCrs(crs_mercator)
    project.setTitle("Flytec OSM offline map render")

    # PBF is exposed by GDAL's OSM driver as thematic vector layers.
    # Keep only the layers needed for a compact navigation basemap.
    for layer_name, display_name, styler in (
        ("multipolygons", "OSM areas", style_areas),
        ("lines", "OSM roads and waterways", style_lines),
    ):
        layer = QgsVectorLayer(f"{pbf}|layername={layer_name}", display_name, "ogr")
        if not layer.isValid():
            raise RuntimeError(f"QGIS/GDAL could not open PBF layer '{layer_name}' from {pbf}")
        styler(layer)
        project.addMapLayer(layer)

    bounds = plan["bounds_unwrapped"]
    geographic = QgsRectangle(bounds["west"], bounds["south"], bounds["east"], bounds["north"])
    transform = QgsCoordinateTransform(crs_wgs84, crs_mercator, project)
    extent = transform.transformBoundingBox(geographic)

    # Initialise QGIS' built-in processing provider in the current desktop session.
    from qgis.analysis import QgsNativeAlgorithms
    if not QgsApplication.processingRegistry().providerById("native"):
        QgsApplication.processingRegistry().addProvider(QgsNativeAlgorithms())
    import processing

    context = processing.createContext()
    context.setProject(project)
    result = processing.run("native:tilesxyzmbtiles", {
        "EXTENT": f"{extent.xMinimum()},{extent.xMaximum()},{extent.yMinimum()},{extent.yMaximum()} [EPSG:3857]",
        "ZOOM_MIN": min(plan["zooms"]),
        "ZOOM_MAX": max(plan["zooms"]),
        "DPI": 96,
        "BACKGROUND_COLOR": QColor("#eef1e9"),
        "ANTIALIAS": True,
        "TILE_FORMAT": 0,
        "METATILESIZE": 4,
        "OUTPUT_FILE": str(output),
    }, context=context)
    if not output.is_file() or output.stat().st_size == 0:
        raise RuntimeError(f"QGIS did not create the MBTiles output: {result}")
    db = sqlite3.connect(f"file:{output.as_posix()}?mode=ro", uri=True)
    try:
        rendered_count = int(db.execute("SELECT COUNT(*) FROM tiles").fetchone()[0])
        rendered_zooms = {int(row[0]) for row in db.execute("SELECT DISTINCT zoom_level FROM tiles")}
    finally:
        db.close()
    if rendered_count == 0:
        raise ValueError("QGIS produced an MBTiles database with no rendered tiles")
    if rendered_count > 6000:
        raise ValueError(f"Rendered MBTiles has {rendered_count} tiles; firmware pack limit is 6000")
    if rendered_zooms != set(plan["zooms"]):
        raise ValueError(f"Rendered zoom levels {sorted(rendered_zooms)} do not match planned {plan['zooms']}")
    preview = QgsRasterLayer(str(output), "Rendered OSM MBTiles preview", "gdal")
    if preview.isValid():
        project.addMapLayer(preview)
        canvas_host = globals().get("iface")
        if canvas_host:
            canvas_host.mapCanvas().setExtent(extent)
            canvas_host.mapCanvas().refresh()
    else:
        print("MBTiles rendered, but QGIS could not reopen it as a raster preview layer.")
    print(f"Rendered {rendered_count} tiles ({plan['unique_tile_count']} planned slots) to {output}")
    print("Next: run mbtiles_area_export.py for the same centre, size and zooms.")
    return result


run()


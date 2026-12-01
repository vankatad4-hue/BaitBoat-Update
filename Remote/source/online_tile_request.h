#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Request construction for the OSM raster client. The renderer passes only
// tiles from its active viewport and applies cache policy before reusing data.
namespace online_tile_request {

static constexpr uint8_t MAX_ZOOM = 19U; // Matches the Remote map renderer.
static constexpr uint32_t TILE_DIMENSION = 256U;
static constexpr char TILE_URL_PREFIX[] = "https://tile.openstreetmap.org/";
static constexpr char USER_AGENT[] =
    "BaitBoat-Update-Remote/0.1 (+https://github.com/vankatad4-hue/BaitBoat-Update)";

struct TileKey {
    uint8_t zoom = 0U;
    uint32_t x = 0U;
    uint32_t y = 0U;
};

inline bool hasTilePngDimensions(const uint8_t *png, size_t size)
{
    // PNG signature + IHDR length/type/dimensions must fit in the first 24 bytes.
    static const uint8_t signature[8] = {
        0x89U, 'P', 'N', 'G', 0x0DU, 0x0AU, 0x1AU, 0x0AU
    };
    if (!png || size < 24U || memcmp(png, signature, sizeof(signature)) != 0 ||
        png[8] != 0U || png[9] != 0U ||
        png[10] != 0U || png[11] != 13U || memcmp(png + 12U, "IHDR", 4U) != 0)
        return false;

    const uint32_t width = (static_cast<uint32_t>(png[16]) << 24U) |
        (static_cast<uint32_t>(png[17]) << 16U) |
        (static_cast<uint32_t>(png[18]) << 8U) | png[19];
    const uint32_t height = (static_cast<uint32_t>(png[20]) << 24U) |
        (static_cast<uint32_t>(png[21]) << 16U) |
        (static_cast<uint32_t>(png[22]) << 8U) | png[23];
    return width == TILE_DIMENSION && height == TILE_DIMENSION;
}

inline bool valid(const TileKey &key)
{
    if (key.zoom > MAX_ZOOM)
        return false;
    const uint32_t tilesPerAxis = 1UL << key.zoom;
    return key.x < tilesPerAxis && key.y < tilesPerAxis;
}

// Build the exact public raster-tile URL. An undersized output buffer is
// cleared on failure so callers cannot accidentally use a truncated URL.
inline bool buildUrl(const TileKey &key, char *output, size_t outputSize)
{
    if (!output || outputSize == 0U)
        return false;
    output[0] = '\0';
    if (!valid(key))
        return false;

    const int written = snprintf(output, outputSize,
        "%s%u/%lu/%lu.png",
        TILE_URL_PREFIX,
        static_cast<unsigned>(key.zoom),
        static_cast<unsigned long>(key.x),
        static_cast<unsigned long>(key.y));
    if (written < 0 || static_cast<size_t>(written) >= outputSize) {
        output[0] = '\0';
        return false;
    }
    return true;
}

} // namespace online_tile_request


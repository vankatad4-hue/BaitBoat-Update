#pragma once
#include <stddef.h>
#include <stdint.h>
constexpr size_t MAP_MANIFEST_LIMIT=2048;
struct MapPackManifest{uint8_t style;uint16_t tileCount;char attribution[256];};
// Validate and parse a bounded manifest; clear out and return false for malformed input.
bool mapPack_parseManifest(const char *bytes,size_t length,MapPackManifest &out);
// Parse a decimal unsigned integer bounded by max without modifying value on failure.
bool mapPack_parseUnsigned(const char *text,unsigned long max,unsigned long &value);

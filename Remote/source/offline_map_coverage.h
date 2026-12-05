#ifndef OFFLINE_MAP_COVERAGE_H
#define OFFLINE_MAP_COVERAGE_H
#include <Arduino.h>
struct CoverageTile { uint8_t z; uint32_t x,y; uint8_t present; };
// Load and validate the map's bounded coverage index from its directory.
bool mapCoverage_begin(const char *root);
// Report whether a valid coverage index is available for queries.
bool mapCoverage_hasIndex();
// Return whether a specific zoom/x/y tile is marked as present in the index.
bool mapCoverage_tilePresent(uint8_t z,uint32_t x,uint32_t y);
// Return planned, present and missing row totals from the loaded index.
void mapCoverage_getStats(uint16_t &planned,uint16_t &present,uint16_t &missing);
// Report whether the latest square-coverage query hit its fixed work cap.
bool mapCoverage_calculationCapped();
// Estimate the indexed tile coverage for a square and zoom list, with a fixed maximum tile budget.
void mapCoverage_checkSquare(double lat,double lon,uint16_t sideM,const uint8_t *zooms,uint8_t zoomCount,uint16_t &needed,uint16_t &covered,uint16_t &missing);
#endif

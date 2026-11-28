#include "objects/solar_roots/solar_root.h"

static inline s32 TruncateFixed8(s32 value)
{
    return value >= 0 ? value >> 8 : -(-value >> 8);
}

void SolarRoot_RegisterCellEffect(struct SolarRootEntry *entry)
{
    TerrainModifiers_RegisterCell(entry->cellOverride, entry->terrainCell, 0,
                                  TruncateFixed8(entry->position.y), 0xff, 0x801);
    entry->occupiesCell = 1;
}

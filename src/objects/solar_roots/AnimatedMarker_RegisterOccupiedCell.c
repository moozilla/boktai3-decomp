#include "objects/solar_roots/solar_root.h"

static inline s32 TruncateFixed8(s32 value)
{
    return value >= 0 ? value >> 8 : -(-value >> 8);
}

void AnimatedMarker_RegisterOccupiedCell(struct SolarRootEntry *entry)
{
    u32 kind = (entry->sprite.flags & 4) ? 2 : 1;
    TerrainModifiers_RegisterCell(entry->cellOverride, entry->terrainCell, kind,
                                  TruncateFixed8(entry->position.y) + 1, 0xff, 0);
    entry->occupiesCell = 1;
}

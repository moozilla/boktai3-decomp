#include "bosses/sabata/sabata_position.h"

static inline s32 SabataPosition_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

s32 Sabata_CanSeePlayer(struct Sabata *sabata)
{
    s32 targetCell;
    struct ContactPosition *position;
    struct ContactPosition *view;
    s32 x;
    s32 z;
    targetCell =
        SabataPosition_CellIndex(sabata->base.playerPositions[0]->x >> 8, sabata->base.playerPositions[0]->z >> 8);
    view = &sabata->base.body.position;
    x = view->x >> 8;
    z = view->z >> 8;
    position = view;
    if (targetCell == SabataPosition_CellIndex(x, z))
        return 1;
    if (((sabata->base.playerBearings[0] - sabata->base.body.direction) & 255) + 0x30U > 0x60)
        return 0;
    if (sabata->base.playerDistances[0] > 0x90000)
        return 0;
    if (!Terrain_IsSegmentBelowHeightLimit(position, sabata->base.playerPositions[0], 10, 256))
        return 0;
    return 1;
}

s32 Sabata_TrackPlayerSighting(struct Sabata *sabata)
{
    s32 result;
    if (!Sabata_CanSeePlayer(sabata))
        result = 0;
    else {
        struct ContactPosition *source = sabata->base.playerPositions[0];
        sabata->lastSeenPlayerPosition = *source;
        result = 1;
    }
    return result;
}

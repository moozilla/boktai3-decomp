#include "bosses/sabata/sabata_position.h"

static inline s32 SabataPosition_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

s32 ActorMovement_CanReachTarget(struct SabataActorState *actor)
{
    s32 targetCell;
    struct ContactPosition *position;
    struct ContactPosition *view;
    s32 x;
    s32 z;
    targetCell =
        SabataPosition_CellIndex(actor->selectedPoint->x >> 8, actor->selectedPoint->z >> 8);
    view = &actor->body.position;
    x = view->x >> 8;
    z = view->z >> 8;
    position = view;
    if (targetCell == SabataPosition_CellIndex(x, z))
        return 1;
    if (((actor->requestedDirection - actor->body.direction) & 255) + 0x30U > 0x60)
        return 0;
    if (actor->threshold > 0x90000)
        return 0;
    if (!Terrain_IsSegmentBelowHeightLimit(position, actor->selectedPoint, 10, 256))
        return 0;
    return 1;
}

s32 SabataPosition_SaveSelectedPoint(struct SabataActorState *actor)
{
    s32 result;
    if (!ActorMovement_CanReachTarget(actor))
        result = 0;
    else {
        struct ContactPosition *source = actor->selectedPoint;
        actor->savedPosition = *source;
        result = 1;
    }
    return result;
}

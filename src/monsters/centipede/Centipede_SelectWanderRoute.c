#include "scene/actor/scene_actor_reset.h"
#include "monsters/centipede/centipede_body.h"
#include "scene/motion/scene_actor_terrain.h"
#include "engine/engine.h"
#include "engine/ram.h"
s32 SceneActorTerrain_GetNeighborCell(void *, s32);
u8 Centipede_HasVisitedRoute(void *, s32);
void Centipede_RecordVisitedRoute(void *, s32);
static inline s32 Tentacle_Abs(s32 x)
{
    return x < 0 ? -x : x;
}
static inline u32 Tentacle_Random(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    index *= 2;
    return *(const u16 *)(RANDOM_TABLE_ADDR + index);
}
static inline s32 Tentacle_Cardinal(u8 direction)
{
    return ((direction + 32) & 255) >> 6;
}

static inline s16 Tentacle_MapWidth(void)
{
    return SceneActorTerrain_Width();
}

static inline void Tentacle_CellCenter(struct ContactPosition *position, s32 cell)
{
    s32 x = Mod(cell, Tentacle_MapWidth());
    s32 z = Div(cell, Tentacle_MapWidth());
    position->x = ((u32)x << 8) + 128;
    position->y = (SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15) << 8;
    position->z = ((u32)z << 8) + 128;
}

void Centipede_SelectWanderRoute(struct ChaseActor *actor)
{
    struct TentacleBody *tentacle = actor->base.context;
    struct CentipedeRoute *route = &tentacle->route;
    s32 cells[4];
    s32 facing = Tentacle_Cardinal(actor->base.body.direction);
    s32 count;
    s32 forward;
    s32 dir;
    s32 i;
    s32 cell;
    u32 surface;
    for (i = 0; i < 4; i++)
        cells[i] = -1;
    count = 0;
    forward = -1;
    surface = (SceneActorTerrain_GetCell(actor->base.terrainCell)->shapeAndHeight) >> 4;
    if ((surface - 1) > 1) {
        if (tentacle->wanderAttempts == 2)
            dir = (facing + 1) & 3;
        else if (tentacle->wanderAttempts == 3)
            dir = (facing + Tentacle_Random()) & 3;
        else
            dir = facing;
    } else
        dir = facing;
    if (tentacle->wanderAttempts > 16) {
        tentacle->wanderDirection = ((actor->base.tracking.heading + 32) & 255) >> 6;
        tentacle->wanderAttempts = 0;
    }
    for (i = 0; i < 4; i++) {
        if (Tentacle_Abs(dir - tentacle->wanderDirection) == 2) {
            dir = (dir + 1) & 3;
            continue;
        }
        if (Tentacle_Abs(dir - facing) == 2) {
            dir = (dir + 1) & 3;
            continue;
        }
        cell = SceneActorTerrain_GetNeighborCell(actor, dir);
        if (cell < 0) {
            dir = (dir + 1) & 3;
            continue;
        }
        if (dir == facing)
            forward = cell;
        else
            cells[count++] = cell;
        dir = (dir + 1) & 3;
    }

    if (count) {
        for (i = 0; i < count; i++) {
            if (!Centipede_HasVisitedRoute(actor, cells[i])) {
                Tentacle_CellCenter(&route->waypoint, cells[i]);
                Centipede_RecordVisitedRoute(actor, cells[i]);
                tentacle->wanderAttempts++;
                tentacle->routeMotionTimer = 40;
                return;
            }
        }

        i = Mod(Tentacle_Random(), count);
        Tentacle_CellCenter(&route->waypoint, cells[i]);
        Centipede_RecordVisitedRoute(actor, cells[i]);
        tentacle->wanderAttempts++;
        tentacle->routeMotionTimer = 40;
    } else if ((forward != (-1)) && (!Centipede_HasVisitedRoute(actor, forward))) {
        Tentacle_CellCenter(&route->waypoint, forward);
        Centipede_RecordVisitedRoute(actor, forward);
        tentacle->wanderAttempts += 8;
        tentacle->routeMotionTimer = 40;
    } else {
        cell = SceneActorTerrain_GetNeighborCell(actor, (tentacle->wanderDirection + 2) & 3);
        if (cell >= 0) {
            Tentacle_CellCenter(&route->waypoint, cell);
            Centipede_RecordVisitedRoute(actor, cell);
            tentacle->wanderAttempts += 2;
            tentacle->routeMotionTimer = 40;
        } else
            tentacle->wanderDirection = (tentacle->wanderDirection + 1) & 3;
    }
}

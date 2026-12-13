#ifndef GUARD_SCENE_ACTOR_TERRAIN_H
#define GUARD_SCENE_ACTOR_TERRAIN_H
#include "engine/engine.h"
#include "scene/collision/contact_actor.h"
#include "link/session/room_actor.h"
#include "scene/terrain/terrain_collision.h"
/* Narrow terrain/query phase of the registered actor. */
struct SceneActorTerrainView {
    u8 unknown0[0x59];
    u8 direction;
    u8 unknown5A[2];
    struct ContactPosition position;
    u8 unknown64[0x190];
    u32 scriptParameterI;
    u32 scriptParameterD;
    u32 scriptParametersG[5];
    u8 unknown210[0xE4];
    u16 terrainCell;
};
u8 *TerrainModifiers_FindCellOverride(s32, s32);
s32 Mod(s32, s32);
s32 Div(s32, s32);
static inline s32 SceneActorTerrain_Width(void)
{
    return ((struct TerrainGrid *)gTerrainMap->cells)->width;
}
/* The cell's properties: a terrain modifier's override if one covers it, else the map's. */
static inline struct TerrainCell *SceneActorTerrain_GetCell(s32 cell)
{
    struct TerrainCellOverride *override = (void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        return &override->cell;
    return &((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
}
static inline void SceneActorTerrain_GetCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, SceneActorTerrain_Width());
    s32 z = Div(cell, SceneActorTerrain_Width());
    position->x = ((u32)x << 8) + 128;
    position->y = (SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15) << 8;
    position->z = ((u32)z << 8) + 128;
}
/* Floor height at POSITION in CELL: the cell's level (low nibble, one level = 256 units), lowered across
 * the cell for the two slope shapes (high nibble 1 slopes along z, 2 along x) by the position's
 * offset inside the cell, which is the coordinate's low byte. Match form, kept visible: the
 * byte is read through a pointer pun; `(u8)position->z` is the plain spelling and changes stack
 * slots in 3 of the 79 units that inline this. */
static inline s32 SceneActorTerrain_GetHeight(s32 cell, const struct ContactPosition *position)
{
    struct TerrainCell *properties = SceneActorTerrain_GetCell(cell);
    u32 kind = properties->shapeAndHeight >> 4;
    s32 height = (properties->shapeAndHeight & 15) << 8;
    switch (kind) {
        case 1:
            height -= *(const u8 *)&position->z;
            break;
        case 2:
            height -= *(const u8 *)&position->x;
            break;
    }
    return height;
}
static inline s32 SceneActorTerrain_GetCellIndex(const struct ContactPosition *position)
{
    s32 x = position->x >> 8;
    s32 z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline void SceneActorTerrain_Subtract(struct ContactPosition *out,
                                              const struct ContactPosition *a,
                                              const struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}
/* Collision-control prefix used by the adjacent reset/disable helpers. */
void SceneActorTerrain_ClearCollisionTimers(struct RoomActor *);
#endif

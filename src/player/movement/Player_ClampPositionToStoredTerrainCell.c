#include "global.h"
#include "player/player.h"
#include "engine/engine.h"
#include "scene/terrain/terrain_collision.h"
#include "scene/motion/scene_actor_terrain.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
u32 Player_IsStatusBit4ActionActive(u32);
u32 MovingPlatform_FindNearPosition(struct SceneVec *);
s32 Mod(s32, s32);
s32 Div(s32, s32);
void Player_ClampPositionToStoredTerrainCell(struct Player *p)
{
    s32 x = p->position.x >> 8;
    s32 z = p->position.z >> 8;
    s32 cell;
    const struct TerrainCell *properties;
    const struct TerrainCellOverride *override;
    s32 cellX, cellZ, minX, maxX, minZ, maxZ;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    override = (const void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        properties = &override->cell;
    else
        properties = &((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
    if (!Player_IsStatusBit4ActionActive(properties->flags))
        return;
    if (p->tetherStatusFlags)
        return;
    if (p->terrainClampBlocked)
        return;
    if (MovingPlatform_FindNearPosition(&p->position))
        return;
    cellX = Mod(p->storedTerrainCell, SceneActorTerrain_Width());
    cellZ = Div(p->storedTerrainCell, SceneActorTerrain_Width());
    cellX <<= 8;
    p->terrainCellCenter.x = cellX + 128;
    cellZ <<= 8;
    p->terrainCellCenter.z = cellZ + 128;
    p->terrainTarget = &p->terrainCellCenter;
    minX = cellX + 1;
    maxX = cellX + 255;
    minZ = cellZ + 1;
    maxZ = cellZ + 255;
    if (p->position.x < minX)
        p->position.x = minX;
    else if (p->position.x > maxX)
        p->position.x = maxX;
    if (p->position.z < minZ)
        p->position.z = minZ;
    else if (p->position.z > maxZ)
        p->position.z = maxZ;
    p->colliderPosition = p->position;
    p->animation.position = *(struct ContactPosition *)&p->position;
    p->terrainClampApplied = 1;
}

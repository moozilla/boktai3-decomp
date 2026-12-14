#include "global.h"
/* LinkPlayer_ClampToRecoveryTerrainCell: same code as Player_ClampPositionToStoredTerrainCell at another address (ported by relatives.py; provisional name) */
#include "player/player.h"
#include "engine/engine.h"
u8 *TerrainModifiers_FindCellOverride(s32, s32);
u32 Player_IsFlaggedWithGlobalModifier10(u32);
u32 MovingPlatform_FindNearPosition(struct ContactPosition *);
s32 Mod(s32, s32);
s32 Div(s32, s32);
void LinkPlayer_ClampToRecoveryTerrainCell(struct Player *p)
{
    s32 x = p->body.position.x >> 8;
    s32 z = p->body.position.z >> 8;
    s32 cell;
    u8 *properties;
    s32 cellX, cellZ, minX, maxX, minZ, maxZ;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    properties = TerrainModifiers_FindCellOverride(cell, 1);
    if (properties)
        properties += 4;
    else
        properties = gTerrainMap->cells + (cell * 4 + 12);
    if (!Player_IsFlaggedWithGlobalModifier10(*(u16 *)(properties + 2)))
        return;
    if (p->tetherStatusFlags)
        return;
    if (p->terrainClampBlocked)
        return;
    if (MovingPlatform_FindNearPosition(&p->body.position))
        return;
    cellX = Mod(p->surface.previousCell, *(s16 *)(gTerrainMap->cells + 4));
    cellZ = Div(p->surface.previousCell, *(s16 *)(gTerrainMap->cells + 4));
    cellX <<= 8;
    p->terrainCellCenter.x = cellX + 128;
    cellZ <<= 8;
    p->terrainCellCenter.z = cellZ + 128;
    p->terrainTarget = &p->terrainCellCenter;
    minX = cellX + 1;
    maxX = cellX + 255;
    minZ = cellZ + 1;
    maxZ = cellZ + 255;
    if (p->body.position.x < minX)
        p->body.position.x = minX;
    else if (p->body.position.x > maxX)
        p->body.position.x = maxX;
    if (p->body.position.z < minZ)
        p->body.position.z = minZ;
    else if (p->body.position.z > maxZ)
        p->body.position.z = maxZ;
    p->colliderPosition = p->body.position;
    p->animation.position = p->body.position;
    p->terrainClampApplied = 1;
}

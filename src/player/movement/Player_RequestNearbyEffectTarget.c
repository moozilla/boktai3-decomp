#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/terrain/terrain_collision.h"

s32 Div(s32, s32);
s32 Mod(s32, s32);
s32 RepeatedEffect_RequestNearby(void *);

void Player_RequestNearbyEffectTarget(struct Player *p)
{
    if (RepeatedEffect_RequestNearby(&p->position) != 0 && p->terrainRecoveryActive == 0) {
        s32 x = Mod(p->storedTerrainCell, ((struct TerrainGrid *)gTerrainMap->cells)->width);
        s32 z = Div(p->storedTerrainCell, ((struct TerrainGrid *)gTerrainMap->cells)->width);
        p->terrainCellCenter.x = (x << 8) + 0x80;
        p->terrainCellCenter.z = (z << 8) + 0x80;
        p->terrainTarget = &p->terrainCellCenter;
        p->terrainRecoveryPhase = 1;
    }
}

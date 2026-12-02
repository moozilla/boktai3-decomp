#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/terrain/terrain_collision.h"
#include "scene/motion/scene_actor_terrain.h"

s32 Div(s32, s32);
s32 Mod(s32, s32);
s32 RepeatedEffect_RequestNearby(void *);

void Player_RequestNearbyEffectTarget(struct Player *p)
{
    if (RepeatedEffect_RequestNearby(&p->position) != 0 && p->terrainRecoveryActive == 0) {
        s32 x = Mod(p->storedTerrainCell, SceneActorTerrain_Width());
        s32 z = Div(p->storedTerrainCell, SceneActorTerrain_Width());
        p->terrainCellCenter.x = (x << 8) + 0x80;
        p->terrainCellCenter.z = (z << 8) + 0x80;
        p->terrainTarget = &p->terrainCellCenter;
        p->terrainRecoveryPhase = 1;
    }
}

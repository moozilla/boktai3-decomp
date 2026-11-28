#include "objects/solar_roots/solar_root.h"
#include "player/player.h"
#include "effects/particles/proximity_emitter.h"
#include "scene/motion/scene_actor_terrain.h"

s32 Player_ApplyForcedFacing(struct Player *, s32, u32, s32, s32, u32);
u32 TetherActor_RequestKindNineAction(u32, u32);

/* Facing away from a flipped marker. */
#define GROWTH_HAZARD_FACING(flags) (((flags) & 4) ? 0 : 0x40)

void SolarRoot_RevealWhenCellVacant(struct SolarRootEntry *entry)
{
    u32 occupied = 0;
    u32 direction;
    struct Player *player = gPlayers[0];
    s32 tetherCell = SceneActorTerrain_GetCellIndex(TetherActor_GetPosition());
    {
        struct ContactCollider *collider = &entry->collider;
        collider->flags |= 4;
    }
    if (player->recoveryTerrainCell == entry->terrainCell) {
        entry->sprite.flags |= 0x200;
        direction = GROWTH_HAZARD_FACING(entry->sprite.flags);
        Player_ApplyForcedFacing(player, 0x80, direction, 0x40, 0, 0);
        occupied = 1;
    }
    if (tetherCell == entry->terrainCell) {
        entry->sprite.flags |= 0x200;
        direction = GROWTH_HAZARD_FACING(entry->sprite.flags);
        TetherActor_RequestKindNineAction(0x80, direction);
        occupied = 1;
    }
    if (!occupied) {
        Sound_PlaySong(0x14a);
        SolarRoot_PlayImpactEffect(entry);
        AnimatedMarker_BeginReveal(entry);
    }
}

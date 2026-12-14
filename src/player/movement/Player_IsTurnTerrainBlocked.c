#include "scene/terrain/terrain_cell_probe.h"
#include "player/player.h"
#include "objects/scene_object.h"
#include "scene/motion/scene_actor_terrain.h"
// confidence=low: tests whether the terrain cell under a position is flush with the actor height or flagged.
s32 Player_IsTurnTerrainBlocked(struct Player *player, const struct ContactPosition *position)
{
    s32 cell = SceneActorTerrain_GetCellIndex(position);
    u32 flags;
    if (SceneActorTerrain_GetHeight(cell, position) != player->body.position.y)
        return 1;
    cell = SceneActorTerrain_GetCellIndex(position);
    flags = cellProps(cell)->flags;
    if (flags & 1)
        return 1;
    return 0;
}

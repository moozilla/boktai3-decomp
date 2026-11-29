#include "player/player.h"
#include "objects/scene_object.h"
#include "scene/motion/scene_actor_terrain.h"
// confidence=low: tests whether the terrain cell under a position is flush with the actor height or flagged.
s32 Player_IsTurnTerrainBlocked(struct Player *player, const struct ContactPosition *position)
{
    s32 cell = SceneActorTerrain_GetCellIndex(position);
    u32 flags;
    if (SceneActorTerrain_GetHeight(cell, position) != player->position.y)
        return 1;
    cell = SceneActorTerrain_GetCellIndex(position);
    flags = ((const struct SceneCell *)SceneActorTerrain_GetCell(cell))->flags;
    if (flags & 1)
        return 1;
    return 0;
}

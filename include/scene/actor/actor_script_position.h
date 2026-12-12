#ifndef GUARD_SCENE_ACTOR_ACTOR_SCRIPT_POSITION_H
#define GUARD_SCENE_ACTOR_ACTOR_SCRIPT_POSITION_H

#include "engine/task.h"
#include "link/wireless/scene_pool.h"
#include "scene/actor/actor_stats.h"

/* Shared prefix of the participant tasks registered in gParticipantActors. */
struct ParticipantActor {
    struct Task task;
    struct ActorStats stats;
};

static inline void ActorStats_SetScriptPosition(struct ActorStats *stats,
                                                const struct ScenePoolVec32 *position,
                                                const struct ActorStats *player)
{
    stats->position.y = position->y << 12;
    stats->position.z = position->z << 12;
    if (player == NULL) {
        stats->movementOffset = 0;
        stats->position.x = position->x << 12;
    } else {
        stats->movementOffset = (position->x << 12) - (player->position.x + player->movementOffset);
        stats->position.x = player->position.x + player->movementOffset + stats->movementOffset;
        stats->relativeOrigin[0] = stats->movementOffset;
        stats->relativeOrigin[2] = stats->position.z;
    }
}

#endif

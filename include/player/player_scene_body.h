#ifndef GUARD_PLAYER_SCENE_BODY_H
#define GUARD_PLAYER_SCENE_BODY_H

#include "engine/task.h"
#include "scene/actor/scene_actor_components.h"

/* The player embeds a scene body at 0x24. Targeting reads the same
 * position through the chase-target layout. */
struct PlayerSceneBody {
    struct Task task;
    s32 slot;
    u32 kind, statusFlags;
    union {
        struct SceneActorBody body;
        struct SceneActorChaseTarget target;
    } scene;
};

#endif

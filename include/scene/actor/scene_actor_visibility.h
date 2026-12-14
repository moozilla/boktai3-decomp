#ifndef GUARD_SCENE_ACTOR_VISIBILITY_H
#define GUARD_SCENE_ACTOR_VISIBILITY_H

#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_state.h"

static inline u8 SceneActorVisibility_IsHidden(struct ChaseActor *actor)
{
    u32 mask = 1;
    if (!actor->base.drawableKind) {
        if (((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.flags &
            mask)
            goto hidden;
        goto visible;
    }
    if (!(((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.flags & mask))
        goto visible;
hidden:
    return 1;
visible:
    return 0;
}

#endif

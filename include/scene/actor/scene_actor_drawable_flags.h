#ifndef GUARD_SCENE_ACTOR_DRAWABLE_FLAGS_H
#define GUARD_SCENE_ACTOR_DRAWABLE_FLAGS_H

#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_registry.h"

/* Set or clear sprite flags (bit 0 hides it) on a room actor's drawable, whichever kind it is:
 * a sequence sprite (drawableKind 0) or a keyframe sprite with its resource (otherwise). */
static inline void ActorStatus_SetDrawableFlags(struct ChaseActor *actor, u32 bits)
{
    if (actor->base.drawableKind == 0)
        ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.flags |= bits;
    else {
        struct AnimSprite *sprite =
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
        sprite->flags |= bits;
    }
}

static inline void ActorStatus_ClearTileFlags(struct AnimSprite *tile, u32 bits)
{
    u32 keep = ~bits;
    tile->flags &= keep;
}

static inline void ActorStatus_ClearDrawableFlags(struct ChaseActor *actor, u32 bits)
{
    if (actor->base.drawableKind == 0)
        SceneActorChase_ClearWordFlags(
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.flags,
            bits);
    else {
        struct AnimSprite *sprite =
            &((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile;
        ActorStatus_ClearTileFlags(sprite, bits);
    }
}

static inline void ActorStatus_SetBodyBit(struct ChaseActor *actor, u32 on)
{
    if (on)
        ActorStatus_SetDrawableFlags(actor, 1);
    else
        ActorStatus_ClearDrawableFlags(actor, 1);
}

#endif

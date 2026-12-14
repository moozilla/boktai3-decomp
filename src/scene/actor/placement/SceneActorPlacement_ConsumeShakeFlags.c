#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_placement.h"

static inline void ShakeDrawable(struct RoomActor *actor, s32 span)
{
    struct ContactPosition *position;
    if (!actor->drawableKind)
        position =
            &((struct SceneActorAnimationSequenceDrawable *)actor->drawable)->sprite.position;
    else
        position = &((struct SceneActorAnimationTileDrawable *)actor->drawable)->tile.position;
    position->x = (u16)position->x - span / 2 +
                  Mod(gRandomTable[gRandomIndex = (gRandomIndex + 1) & 1023], span);
    position->z = (u16)position->z - span / 2 +
                  Mod(gRandomTable[gRandomIndex = (gRandomIndex + 1) & 1023], span);
}

u32 SceneActorPlacement_ConsumeShakeFlags(struct ChaseActor *argument)
{
    struct RoomActor *actor = (void *)argument;
    if (!SceneActor_ActionsBlocked((void *)actor) && actor->reactionFlags) {
        u16 *flags;
        if (SceneActor_TestPendingFlag((void *)actor, 0x10, &flags)) {
            ShakeDrawable(actor, 10);
            SceneActorPlacement_ClearFlags(flags, ~0x10);
        } else if (SceneActorPlacement_TestFlags(flags, 0x20)) {
            ShakeDrawable(actor, 16);
            SceneActorPlacement_ClearFlags(flags, ~0x20);
        } else
            return 0;
        return 1;
    }
    return 0;
}

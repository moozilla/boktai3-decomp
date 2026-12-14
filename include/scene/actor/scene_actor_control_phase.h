#ifndef GUARD_SCENE_ACTOR_CONTROL_PHASE_H
#define GUARD_SCENE_ACTOR_CONTROL_PHASE_H
#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_behavior.h"
/*
 * The first word of a class's own fields, read through RoomActor.context. Only bee.c (Bee.flags)
 * and SpritePool_ConsumeStateFlag still use this view; the Bat reads its own struct Bat
 * (include/monsters/bat.h).
 */
struct SceneActorControlState {
    u8 unknown0[0x3D4];
    u32 flags3D4;
};
/* The object that owns the actor (RoomActor.context): every class passes itself. */
static inline struct SceneActorControlState *SceneActorControl_GetState(struct ChaseActor *actor)
{
    return actor->base.context;
}
static inline u8 SceneActorControl_TakeFlag(u8 *flag)
{
    if (*flag) {
        *flag = 0;
        return 1;
    }
    return 0;
}
static inline u8 SceneActorControl_TakeStateEntry(struct ChaseActor *actor)
{
    return SceneActorControl_TakeFlag(&actor->base.stateEntered);
}

#endif

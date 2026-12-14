#ifndef GUARD_SCENE_ACTOR_CONTROL_PHASE_H
#define GUARD_SCENE_ACTOR_CONTROL_PHASE_H
#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_behavior.h"
/* Tentative view of actor3D0's control context, shared by the 082A6C family. */
struct SceneActorControlState {
    u8 unknown0[0x3D4];
    u32 flags3D4;
    u16 returnHeight; /* Reference height in SceneActorControl_UpdateShadowReturnPhase. */
    u8 pulseInterval, unknown3DB;
    u8 maxElapsed, savedDirection;
    u8 unknown3DE[8];
    u8 elapsed, startTick;
    u8 unknown3E8[5];
    u8 randomDelay3ED;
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

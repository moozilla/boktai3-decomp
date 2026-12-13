#ifndef GUARD_SCENE_ACTOR_TERRAIN_REACTION_H
#define GUARD_SCENE_ACTOR_TERRAIN_REACTION_H
#include "scene/actor/scene_actor_state.h"

static inline u8 SceneActorTerrain_ExcludesCategory(u32 category)
{
    u32 relative = category - 0x11;
    if (relative <= 3 || category == 0x17)
        return 1;
    return 0;
}
static inline void SceneActorTerrain_InstallControl(struct ChaseActor *actor, void *sink, u8 kind)
{
    actor->base.controlEntered = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = sink;
    actor->base.controlFrame = 0;
    {
        u32 *flags = &actor->base.pendingControlFlags;
        u32 mask = ~1;
        *flags &= mask;
    }
    actor->base.pendingControl = 0;
}
static inline void SceneActorTerrain_EnterState(struct ChaseActor *actor, u8 state, u8 phase,
                                                u8 behavior)
{
    actor->base.state = state;
    actor->base.phase = phase;
    actor->base.behavior = behavior;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

#endif

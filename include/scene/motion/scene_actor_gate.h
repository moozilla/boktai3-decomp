#ifndef GUARD_SCENE_ACTOR_GATE_H
#define GUARD_SCENE_ACTOR_GATE_H

#include "scene/motion/scene_actor_chase_shared.h"

/* Arrival clears the pending flag before checking whether to turn.
 * The motion flag selects the gate control instead of the alternate entry. */
enum {
    SCENE_ACTOR_GATE_PENDING = 4,
    SCENE_ACTOR_MOTION_GATE_CONTROL = 0x80,
};

static inline void SceneActorChase_ArmGate(struct ChaseActor *actor)
{
    SceneActorChase_GroupSetFlags(&actor->group, SCENE_ACTOR_GATE_PENDING);
    SceneActorChase_SetMotionFlags(actor, SCENE_ACTOR_MOTION_GATE_CONTROL);
    actor->group.common.gate.counter = actor->group.common.gate.duration;
}

#endif

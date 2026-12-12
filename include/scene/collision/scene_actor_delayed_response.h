#ifndef GUARD_SCENE_ACTOR_DELAYED_RESPONSE_H
#define GUARD_SCENE_ACTOR_DELAYED_RESPONSE_H

#include "scene/motion/scene_actor_chase_types.h"

static inline void SceneActorDelay_Configure(struct SceneActorResponseState *response,
                                             void *control, u8 state, u8 phase, u8 behavior,
                                             s32 duration)
{
    response->timed.threshold = duration;
    response->timed.control = control;
    response->timed.state = state;
    response->timed.phase = phase;
    response->timed.behavior = behavior;
}

static inline void SceneActorDelay_Prepare(struct SceneActorResponseState *response, void *control,
                                           u8 behavior, s32 duration)
{
    SceneActorDelay_Configure(response, control, 0, 0, behavior, duration);
}

#endif

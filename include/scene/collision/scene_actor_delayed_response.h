#ifndef GUARD_SCENE_ACTOR_DELAYED_RESPONSE_H
#define GUARD_SCENE_ACTOR_DELAYED_RESPONSE_H

#include "scene/motion/scene_actor_chase_types.h"

/* A delayed response starts with the saved controller's eight-byte record. */
struct SceneActorDelayedResponse {
    struct SceneActorChaseSavedControl saved;
    u8 state, phase, behavior, kind;
    s32 delay;
    void *control;
};

static inline void SceneActorDelay_SetTimerAndControl(struct SceneActorDelayedResponse *response,
                                                      void *control, s32 duration)
{
    response->delay = duration;
    response->control = control;
}

static inline void SceneActorDelay_Prepare(struct SceneActorDelayedResponse *response,
                                           void *control, u32 behavior, s32 duration)
{
    SceneActorDelay_SetTimerAndControl(response, control, duration);
    response->state = 0;
    response->phase = 0;
    response->behavior = behavior;
}

static inline void SceneActorDelay_Configure(struct SceneActorDelayedResponse *response,
                                             void *control, u8 state, u8 phase, u32 behavior,
                                             s32 duration)
{
    SceneActorDelay_SetTimerAndControl(response, control, duration);
    response->state = state;
    response->phase = phase;
    response->behavior = behavior;
}

#endif

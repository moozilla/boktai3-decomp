#include "octopus.h"

s32 SceneActorReaction_FindAdjacentTarget(struct SceneActorRegistryResetView *, s32);

void sub_080E9C20(void);

static inline void ResetState(struct SceneActorRegistryResetView *a, u32 zero)
{
    a->state2A8 = zero;
    a->phase2A9 = zero;
    a->behavior2AA = zero;
    a->counter2AC = zero;
    a->field2B1 = 1;
}

static inline void BeginControl(struct SceneActorRegistryResetView *actor, s32 zero)
{
    u32 three = 3;
    actor->state2A8 = three;
    actor->phase2A9 = zero;
    actor->behavior2AA = zero;
    actor->counter2AC = zero;
    actor->field2B1 = 1;
    actor->field2B2 = 1;
    actor->field2B0 = zero;
    actor->field2B5 = three;
    actor->target = sub_080E9C20;
    actor->field2C8 = zero;
    actor->flags114 &= ~1;
    actor->word104 = zero;
}

void SceneActorReaction_WaitForAdjacentTarget(struct SceneActorRegistryResetView *a)
{
    struct Octopus *ctx = a->context;
    struct SceneActorChaseTarget *target = (void *)a->tracking.target;
    s32 found;
    s32 zero;
    if (SceneActorControl_TakeFlag(&a->field2B1))
        ctx->missedTargets = 0;
    found = SceneActorReaction_FindAdjacentTarget(a, 1);
    if (!found) {
        if (ctx->missedTargets > ctx->targetWaitLimit)
            ResetState(a, found);
        else
            ctx->missedTargets++;
    } else
        ctx->missedTargets = 0;
    if ((s32)a->counter2AC > 30 && (zero = ctx->missedTargets) == 0) {
        struct ContactPosition *position = &a->body.position;
        a->body.direction =
            Math_Atan2(target->position.x - position->x, target->position.z - position->z);
        BeginControl(a, zero);
    }
    a->counter2AC++;
}

#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"
#include "scene/motion/scene_actor_charge_offset.h"

void SceneActors_SpawnSparkBurst(void *, s32);
s32 Script_Call(u32, void *);
void SceneActorAnimation_UpdateDirectionalCallback(struct StateActor *);

static inline void SceneGraphicsActor_DecayScale(struct Count *count)
{
    if (count->hoverMin > 23)
        count->hoverMin -= 24;
    else
        count->hoverMin = 0;
    if (count->hoverMax > 23)
        count->hoverMax -= 24;
    else
        count->hoverMax = 0;
}

static inline void SceneGraphicsActor_ResetVariant(struct Count *count)
{
    count->hoverMin = 0;
    count->hoverMax = 0;
    count->floating = 0;
}

/* Update the reaction sway and restore the directional state when it completes. */
void Count_UpdateSwayReaction(struct StateActor *base, int time)
{
    struct Count *count = (struct Count *)base;
    struct SceneActorBody *body = &count->base.body;

    if (base->actionChanged) {
        int sequence;
        base->actionChanged = 0;
        SceneActors_SetFacing(base, count->hitAngle + 0x80);
        sequence = (count->formFlags & 1) ? 11 : 49;
        SceneActors_StartDirectionalAnimation(base, &count->animation,
                                              (int)&count->animationResource, sequence, 2, 1, 4);
        if (count->guardBreakHit)
            Sound_PlaySongChecked(0x34E);
        Sound_PlaySongChecked(0x34F);
    }

    if (time <= 15)
        SceneActor_SetChargeOffset(count->hitAngle, &body->motion, 16 - time);
    SceneGraphicsActor_DecayScale(count);
    count->reactionDelay = 8;
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(base, 12);
    if (count->guardBreakHit && !(time & 3))
        SceneActors_SpawnSparkBurst(count, 0);

    if (count->animation.status & 2) {
        SceneActorState_EnterAction(
            base, (void (*)(void *, int))SceneActorAnimation_UpdateDirectionalCallback, 1);
        if (count->guardBreakHit) {
            count->formFlags &= ~1;
            count->guardBreakHit = 0;
            if (count->guardBreakScript) {
                Script_Call(count->guardBreakScript, 0);
                count->guardBreakScript = 0;
            }
        }
        SceneGraphicsActor_ResetVariant(count);
    } else {
        SceneActorState_SetFlags(base, 1);
    }
}

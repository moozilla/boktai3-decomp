#include "scene/actor/scene_actors.h"
#include "bosses/count/scene_graphics_actor.h"
#include "scene/motion/scene_actor_charge_offset.h"

void SceneActors_SpawnSparkBurst(void *, s32);
s32 Script_Call(u32, void *);
void SceneActorAnimation_UpdateDirectionalCallback(struct StateActor *);

static inline void SceneGraphicsActor_DecayScale(struct SceneGraphicsActor *actor)
{
    if (actor->graphics.scaleMin > 23)
        actor->graphics.scaleMin -= 24;
    else
        actor->graphics.scaleMin = 0;
    if (actor->graphics.scaleMax > 23)
        actor->graphics.scaleMax -= 24;
    else
        actor->graphics.scaleMax = 0;
}

static inline void SceneGraphicsActor_ResetVariant(struct SceneGraphicsActor *actor)
{
    actor->graphics.scaleMin = 0;
    actor->graphics.scaleMax = 0;
    actor->variant = 0;
}

/* Update the reaction sway and restore the directional state when it completes. */
void Count_UpdateSwayReaction(struct StateActor *base, int time)
{
    struct SceneGraphicsActor *actor = (struct SceneGraphicsActor *)base;
    struct SceneActorBody *body = &actor->body;

    if (base->actionChanged) {
        int sequence;
        base->actionChanged = 0;
        SceneActors_SetFacing(base, actor->hitAngle + 0x80);
        sequence = (actor->graphics.animationFlags & 1) ? 11 : 49;
        SceneActors_StartDirectionalAnimation(base, &actor->animation,
                                              (int)&actor->animationResource, sequence, 2, 1, 4);
        if (actor->specialReaction)
            Sound_PlaySongChecked(0x34E);
        Sound_PlaySongChecked(0x34F);
    }

    if (time <= 15)
        SceneActor_SetChargeOffset(actor->hitAngle, &body->motion, 16 - time);
    SceneGraphicsActor_DecayScale(actor);
    actor->graphics.reactionDelay = 8;
    SceneGraphicsActor_ClearPendingDamage(actor);
    SceneActorState_SetFlags(base, 12);
    if (actor->specialReaction && !(time & 3))
        SceneActors_SpawnSparkBurst(actor, 0);

    if (actor->animation.status & 2) {
        SceneActorState_EnterAction(
            base, (void (*)(void *, int))SceneActorAnimation_UpdateDirectionalCallback, 1);
        if (actor->specialReaction) {
            actor->graphics.animationFlags &= ~1;
            actor->specialReaction = 0;
            if (actor->graphics.reactionScript) {
                Script_Call(actor->graphics.reactionScript, 0);
                actor->graphics.reactionScript = 0;
            }
        }
        SceneGraphicsActor_ResetVariant(actor);
    } else {
        SceneActorState_SetFlags(base, 1);
    }
}

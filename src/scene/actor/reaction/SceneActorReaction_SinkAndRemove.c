#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/actor/scene_actor_drawable_flags.h"
void SceneActorAttachment_ReplaceResponseSlot(struct ChaseActor *, u32, u32, u32);
void SceneActorEffects_AdvanceSteps(void *, u32);
void SceneActorReaction_BeginHiddenDefeat(struct ChaseActor *);
static inline u8 IsControlled(struct ChaseActor *a)
{
    if (a->base.object == (void *)1)
        return 1;
    return 0;
}

void SceneActorReaction_SinkAndRemove(struct ChaseActor *actor, s32 frame)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        struct ContactCollider *collider = &actor->base.colliderA;
        u32 category = actor->base.category;
        if (IsControlled(actor))
            SceneActorReaction_ResetRouteControl(actor, &actor->group.common.control);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
        if (category != 2 && category != 22) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 1, (u8)category);
        }
        collider->flags |= 4;
        ActorStatus_ClearDrawableFlags(actor, 1);
        SceneActorTerrain_EnterState(actor, 3, 0, 0);
        actor->base.attachmentTimer = 0;
        actor->base.restart = 0;
        collider->responseValue = 0;
        actor->base.hitLockTimer = 0;
        SceneActorChase_SetStatusFlags(actor, 0x20000);
    }
    if (frame > 6) {
        actor->base.body.position.y -= (u32)(frame - 6) * 30;
        if (!actor->base.drawableKind)
            ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.position =
                actor->base.body.position;
        else
            ((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile.position =
                actor->base.body.position;
        if (frame > 8) {
            u16 zeroWord = 0;
            {
                s16 health = zeroWord;
                actor->base.health = health;
            }
            SceneActorChase_SetMotionFlags(actor, 8);
            SceneActorChase_SetBehaviorFlags(actor, 0x400);
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 127, 0);
            SceneActorAttachment_ReplaceResponseSlot(actor, 1, 127, 0);
            SceneActorAttachment_ReplaceResponseSlot(actor, 3, 127, 0);
            SceneActorEffects_AdvanceSteps(actor, 4);
            SceneActorTerrain_InstallControl(actor, SceneActorReaction_BeginHiddenDefeat, 23);
            ActorStatus_SetDrawableFlags(actor, 1);
        }
    }
}

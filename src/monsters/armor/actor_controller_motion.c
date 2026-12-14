#include "monsters/armor/actor_controller.h"
static const struct ArmorAnimationRequest sActorControllerRetreatAnimations[4] = {
    {2}, {3}, {3, 1}, {2, 1}};

u32 ActorController_SetAnimation(struct SceneCombatActor *, const void *, u32);

void ActorController_UpdateRetreatMotion(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            ActorController_SetAnimation(
                actor, &sActorControllerRetreatAnimations[((actor->heading + 0x60) >> 6) & 3], 2);
            actor->actionPhase++;
            actor->actionReady = 0;
            actor->anim.durationScale = 12;
            SceneCombatActor_SelectFirstCollider(actor);
            actor->flags |= ARMOR_FLAG_MOVING;
            /* fall through */
        case 1:
            ActorController_SetMotion(&actor->body.motion, (actor->heading + 0x80) & 255, 20);
            if (actor->animationComplete) {
                actor->actionPhase = ARMOR_PHASE_DONE;
                actor->actionReady = 1;
            }
            break;
    }
}
static const struct ArmorAnimationRequest sActorControllerTimedMotionAnimations[4] = {
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}};

void ActorController_UpdateTimedMotion(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0: {
            Armor_SetAnimationFromStart(
                actor, &sActorControllerTimedMotionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            MotionTarget_SetFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
            actor->flags |= ARMOR_FLAG_MOVING;
        } break;
        case 1:
            if (actor->actionCounter > 9) {
                actor->actionPhase = ARMOR_PHASE_DONE;
                actor->actionReady = 1;
            }
            break;
    }
    ActorController_SetMotion(&actor->body.motion, actor->motionHeading, 25);
}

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
            actor->animationDuration = 12;
            SceneCombatActor_SelectFirstCollider(actor);
            actor->flags |= 0x20;
            /* fall through */
        case 1:
            ActorController_SetMotion(&actor->velocity, (actor->heading + 0x80) & 255, 20);
            if (actor->animationComplete) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}
static const struct ArmorAnimationRequest sActorControllerTimedMotionAnimations[4] = {
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}};

void ActorController_UpdateTimedMotion(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *motion;
    u32 one;
    switch (actor->actionPhase) {
        case 0: {
            Armor_SetAnimationFromStart(
                actor, &sActorControllerTimedMotionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            ActorController_SelectDefenseColliders(actor);
            motion = &actor->colliderGroup.motion;
            one = 1;
            motion->flags |= one;
            actor->flags |= 0x20;
        } break;
        case 1:
            if (actor->actionCounter > 9) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
    ActorController_SetMotion(&actor->velocity, actor->motionHeading, 25);
}

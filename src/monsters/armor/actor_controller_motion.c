#include "monsters/armor/actor_controller.h"

extern u32 gActorControllerRetreatAnimations[];

u32 ActorController_SetAnimation(struct SceneCombatActor *, const void *, u32);

void ActorController_UpdateRetreatMotion(struct SceneCombatActor *actor)
{
    switch (actor->actionPhase) {
        case 0:
            ActorController_SetAnimation(actor, &gActorControllerRetreatAnimations[((actor->heading + 0x60) >> 6) & 3],
                                         2);
            actor->actionPhase++;
            actor->actionReady = 0;
            actor->animationDuration = 12;
            ActorController_SelectDefenseColliders(actor);
            ActorController_ClearMotionFlags(&actor->colliderGroup.motion, 1);
            actor->flags |= 0x20;
        case 1:
            ActorController_SetMotion(&actor->velocity, (actor->heading + 0x80) & 255, 20);
            if (actor->animationComplete) {
                actor->actionPhase = 0xFF;
                actor->actionReady = 1;
            }
            break;
    }
}

extern u32 gActorControllerTimedMotionAnimations[];

void ActorController_UpdateTimedMotion(struct SceneCombatActor *actor)
{
    struct ActorControllerMotion *motion;
    u32 one;
    switch (actor->actionPhase) {
        case 0: {
            Armor_SetAnimationFromStart(actor, &gActorControllerTimedMotionAnimations[((actor->heading + 0x60) >> 6) & 3]);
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

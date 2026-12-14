#include "monsters/armor/scene_combat_actor.h"

s32 ActorController_SetBehavior(struct SceneCombatActor *, s32);
s32 DamageNumberDisplay_Show(void *, u32, u32, const struct ContactPosition *,
                             const struct ContactPosition *, s32);
void SceneHud_SetTimedState(u32, s32, u32, u32, u32, u32);

s32 Armor_ReceiveTargetEvent(struct SceneActorBody *body, s32 event, s32 value)
{
    struct SceneCombatActor *actor = body->owner;
    if (event == 0) {
        s32 damage = value;
        actor->health -= damage;
        if (actor->health <= 0) {
            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_DEFEAT);
            actor->flags |= ARMOR_FLAG_DEFEATED;
        } else {
            actor->behaviorPhase = ARMOR_PHASE_DONE;
            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_KNOCKED);
        }
        SceneHud_SetTimedState(actor->actorId, actor->health, actor->maxHealth, 5, 0, -1);
        if (damage > 0)
            DamageNumberDisplay_Show(&actor->colliderGroup.colliders[2], damage, 0,
                                     &actor->colliderGroup.colliders[2].position,
                                     &actor->colliderGroup.colliders[2].offset, 1);
        return 1;
    }
    if (event == 1) {
        Armor_SetPlanarVelocity(actor, (actor->heading + 0xa0) & 0xc0, 30);
        if (!(actor->flags & ARMOR_FLAG_DEFEATED)) {
            actor->behaviorPhase = ARMOR_PHASE_DONE;
            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FLINCH);
        }
        return 1;
    }
    return 0;
}

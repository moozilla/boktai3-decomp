#include "monsters/armor/armor_ai.h"
#include "monsters/armor/actor_controller.h"
#include "bosses/vanargand/vanargand_parts.h"

s32 DirectionalActor_TryBeginState(struct SceneCombatActor *actor, u32 state)
{
    if (!actor->actionReady)
        return 0;
    if (actor->action == state && actor->actionPhase != ARMOR_PHASE_DONE)
        return 0;
    actor->action = state;
    actor->actionPhase = 0;
    actor->actionCounter = 0;
    actor->colliderGroup.colliders[0].flags |= CONTACT_COLLIDER_DISABLED;
    actor->flags &= ~ARMOR_FLAG_GUARDING;
    return 1;
}

s32 Armor_TryStartAction(struct SceneCombatActor *actor, s32 action)
{
    if (!actor->actionReady)
        return 0;
    actor->action = action;
    actor->actionPhase = 0;
    actor->actionCounter = 0;
    actor->colliderGroup.colliders[0].flags |= CONTACT_COLLIDER_DISABLED;
    actor->flags &= ~ARMOR_FLAG_GUARDING;
    return 1;
}

s32 ActorController_ForceAction(struct SceneCombatActor *actor, u8 action)
{
    actor->action = action;
    actor->actionPhase = 0;
    actor->actionCounter = 0;
    actor->colliderGroup.colliders[0].flags |= CONTACT_COLLIDER_DISABLED;
    actor->flags &= ~ARMOR_FLAG_GUARDING;
    return 1;
}

u32 ActorController_StartTurn(struct SceneCombatActor *actor, u32 heading)
{
    s32 delta;
    actor->targetHeading = heading;
    delta = (actor->targetHeading - actor->heading) & 0xff;
    if (delta <= 0x80) {
        return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_POSITIVE);
    }
    return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_NEGATIVE);
}

u32 Armor_StartFastTurn(struct SceneCombatActor *actor, u32 heading)
{
    s32 delta;
    actor->targetHeading = heading;
    delta = (actor->targetHeading - actor->heading) & 0xff;
    if (delta <= 0x80) {
        return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_POSITIVE_FAST);
    }
    return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_NEGATIVE_FAST);
}

u32 Armor_StartFasterTurn(struct SceneCombatActor *actor, u32 heading)
{
    s32 delta;
    actor->targetHeading = heading;
    delta = (actor->targetHeading - actor->heading) & 0xff;
    if (delta <= 0x80) {
        return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_POSITIVE_FASTER);
    }
    return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_NEGATIVE_FASTER);
}

u32 Armor_StartSlowTurn(struct SceneCombatActor *actor, u32 heading)
{
    s32 delta;
    actor->targetHeading = heading;
    delta = (actor->targetHeading - actor->heading) & 0xff;
    if (delta <= 0x80) {
        return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_POSITIVE_SLOW);
    }
    return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_NEGATIVE_SLOW);
}

u32 ActorController_StartAlternateTurn(struct SceneCombatActor *actor, u32 heading)
{
    s32 delta;
    actor->targetHeading = heading;
    delta = (actor->targetHeading - actor->heading) & 0xff;
    if (delta <= 0x80) {
        return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_POSITIVE_QUICK);
    }
    return DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TURN_NEGATIVE_QUICK);
}

s32 ActorController_SetBehavior(struct SceneCombatActor *actor, s32 behavior)
{
    if (actor->behavior == behavior && actor->behaviorPhase != ARMOR_PHASE_DONE)
        return 0;
    actor->behavior = behavior;
    actor->behaviorPhase = 0;
    actor->behaviorCounter = 0;
    return 1;
}

u32 ActorController_SetBehaviorIfFinished(struct SceneCombatActor *actor, u32 behavior)
{
    if (actor->behavior != behavior) {
        if (actor->behaviorPhase == ARMOR_PHASE_DONE) {
            actor->behavior = behavior;
            actor->behaviorPhase = 0;
            actor->behaviorCounter = 0;
            return 1;
        }
    }
    return 0;
}

u32 ActorController_IsNearTarget(struct SceneCombatActor *actor)
{
    struct ContactPosition delta;
    Vanargand_Difference(&delta, &actor->navigation.destination, &actor->body.position);
    if (delta.x < 0)
        delta.x = -delta.x;
    if (delta.z < 0)
        delta.z = -delta.z;
    return delta.x + delta.z < 0xc0;
}

void Armor_BehaviorIdle(struct SceneCombatActor *actor)
{
    DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STAND);
}

void ActorController_UpdateTargetMovement(struct SceneCombatActor *actor, s32 movementMode,
                                          s32 attackMode)
{
    struct ContactPosition targetPosition;
    if ((actor->behaviorCounter & 7) == 0) {
        targetPosition.x = gGameState->positionX;
        targetPosition.y = gGameState->positionY;
        targetPosition.z = gGameState->positionZ;
        if (Terrain_ApplyBlocked(&actor->navigation, &actor->body.position, &targetPosition) == 1) {
            actor->behaviorPhase = 1;
        } else if (ActorController_IsNearTarget(actor) == 0) {
            actor->behaviorPhase = 1;
        }
    }
    if (actor->behaviorPhase == 0) {
        DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STAND);
    } else if (actor->behaviorPhase == 1) {
        u32 targetHeading =
            NavMesh_SteerCardinal(&actor->navigation, &actor->body.position, actor->heading, 0x40);
        if (ActorController_IsNearTarget(actor) != 0) {
            actor->behaviorPhase = 0;
            DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STAND);
        } else if (actor->actionReady != 0) {
            if (NavMesh_ConsumeProbeEvent(&actor->navigation.status) != 0) {
                switch (movementMode) {
                    case 0:
                        ActorController_StartTurn(actor, targetHeading);
                        break;
                    case 1:
                        Armor_StartSlowTurn(actor, targetHeading);
                        break;
                    case 2:
                        Armor_StartFastTurn(actor, targetHeading);
                        break;
                    case 3:
                        Armor_StartFasterTurn(actor, targetHeading);
                        break;
                }
            } else {
                switch (attackMode) {
                    case 1:
                        DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK_SCATTER);
                        break;
                    case 2:
                        DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK_FAST_TRAIL);
                        break;
                    case 0:
                        switch (movementMode) {
                            case 0:
                                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK);
                                break;
                            case 1:
                                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK_SLOW);
                                break;
                            case 2:
                                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK_FAST);
                                break;
                            case 3:
                                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_WALK_FASTER);
                                break;
                        }
                        break;
                }
            }
        }
    }
}

void Armor_BehaviorApproach(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_NORMAL, ARMOR_GAIT_PLAIN);
}

void Armor_BehaviorApproachFast(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_FAST, ARMOR_GAIT_PLAIN);
}

void Armor_BehaviorApproachFaster(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_FASTER, ARMOR_GAIT_PLAIN);
}

void Armor_BehaviorApproachSlow(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_SLOW, ARMOR_GAIT_PLAIN);
}

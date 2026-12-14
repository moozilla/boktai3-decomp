#include "global.h"
#include "monsters/armor/actor_controller.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"

void Armor_QueueFallingParts(struct ArmorLaunchGroup *);

/* ARMOR_BEHAVIOR_DROP_PARTS: pose with a flash, drop the parts, pose again after 20 frames. */
void Armor_BehaviorDropParts(struct SceneCombatActor *actor)
{
    u8 phase = actor->behaviorPhase;
    switch (phase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_POSE_FLASH) != 0) {
                actor->behaviorPhase = 1;
                actor->behaviorCounter = 0;
            }
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                Armor_QueueFallingParts(&actor->parts);
                actor->behaviorPhase = 2;
                actor->behaviorCounter = 0;
            }
            break;
        case 2:
            if (actor->behaviorCounter > 19 &&
                Armor_TryStartAction(actor, ARMOR_ACTION_POSE_PALETTE) != 0)
                actor->behaviorPhase = 3;
            break;
        case 3:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* ARMOR_BEHAVIOR_SIDESTEP: move a quarter turn to a random side of the player. */
void Armor_BehaviorSidestep(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0: {
            s32 direction = Math_Atan2(gGameState->positionX - actor->body.position.x,
                                       gGameState->positionZ - actor->body.position.z);
            u32 random;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            random = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            if (random & 0x10)
                direction += 0x40;
            else
                direction -= 0x40;
            direction += 0x10;
            direction &= 0xe0;
            actor->motionHeading = direction;
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_TIMED_MOVE))
                actor->behaviorPhase = 1;
            break;
        }
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE: face the player, run for ten frames, then slam and
 * slide. */
void Armor_UpdateFacingActionSequence(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0: {
            s32 direction = Math_Atan2(gGameState->positionX - actor->body.position.x,
                                       gGameState->positionZ - actor->body.position.z);
            direction = (direction + 0x20) & 0xc0;
            if (actor->heading != direction) {
                if (ActorController_StartAlternateTurn(actor, direction))
                    actor->behaviorPhase = 1;
                break;
            }
            actor->behaviorPhase = 1;
        }
        case 1:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_RUN))
                actor->behaviorPhase = 2;
            break;
        case 2:
            if (actor->behaviorCounter > 9 &&
                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_SLAM_SLIDE))
                actor->behaviorPhase = 3;
            break;
        case 3:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* Run at the player along the x or z axis, turning onto the other axis once the Armor has
 * passed the player by 0x200 or hit a wall. Phases: 0 pick the axis; odd 1-7 start the run
 * west, east, north, south; even 2-8 run until past; 9-12 turn to face 0xc0, 0x40, 0x80, 0. */
void Armor_UpdateAxisChase(struct SceneCombatActor *actor, s32 fast)
{
    s32 dx = gGameState->positionX - actor->body.position.x;
    s32 dz = gGameState->positionZ - actor->body.position.z;
    s32 runAction = ARMOR_ACTION_RUN;
    if (fast)
        runAction = ARMOR_ACTION_RUN_TRAIL;
    while (1) {
        switch (actor->behaviorPhase) {
            case 0:
                if (dx > 0) {
                    if (actor->heading == 0)
                        actor->behaviorPhase = 3;
                    else
                        actor->behaviorPhase = 12;
                } else if (dx < 0) {
                    if (actor->heading == 0x80)
                        actor->behaviorPhase = 1;
                    else
                        actor->behaviorPhase = 11;
                } else if (dz >= 0) {
                    if (actor->heading == 0x40)
                        actor->behaviorPhase = 7;
                    else
                        actor->behaviorPhase = 10;
                } else {
                    if (actor->heading == 0xc0)
                        actor->behaviorPhase = 5;
                    else
                        actor->behaviorPhase = 9;
                }
                continue;
            case 1:
                if (DirectionalActor_TryBeginState(actor, runAction))
                    actor->behaviorPhase = 2;
                break;
            case 2:
                if (dx > 0x200 || (actor->flags & ARMOR_FLAG_BLOCKED)) {
                    if (dz < 0)
                        actor->behaviorPhase = 9;
                    else
                        actor->behaviorPhase = 10;
                }
                break;
            case 3:
                if (DirectionalActor_TryBeginState(actor, runAction))
                    actor->behaviorPhase = 4;
                break;
            case 4:
                if (dx < -0x200 || (actor->flags & ARMOR_FLAG_BLOCKED)) {
                    if (dz < 0)
                        actor->behaviorPhase = 9;
                    else
                        actor->behaviorPhase = 10;
                }
                break;
            case 5:
                if (DirectionalActor_TryBeginState(actor, runAction))
                    actor->behaviorPhase = 6;
                break;
            case 6:
                if (dz > 0x200 || (actor->flags & ARMOR_FLAG_BLOCKED)) {
                    if (dx < 0)
                        actor->behaviorPhase = 11;
                    else
                        actor->behaviorPhase = 12;
                }
                break;
            case 7:
                if (DirectionalActor_TryBeginState(actor, runAction))
                    actor->behaviorPhase = 8;
                break;
            case 8:
                if (dz < -0x200 || (actor->flags & ARMOR_FLAG_BLOCKED)) {
                    if (dx < 0)
                        actor->behaviorPhase = 11;
                    else
                        actor->behaviorPhase = 12;
                }
                break;
            case 9:
                if (Armor_StartFastTurn(actor, 0xc0))
                    actor->behaviorPhase = 5;
                break;
            case 10:
                if (Armor_StartFastTurn(actor, 0x40))
                    actor->behaviorPhase = 7;
                break;
            case 11:
                if (Armor_StartFastTurn(actor, 0x80))
                    actor->behaviorPhase = 1;
                break;
            case 12:
                if (Armor_StartFastTurn(actor, 0))
                    actor->behaviorPhase = 3;
                break;
        }
        break;
    }
}

void Armor_BehaviorAxisChase(struct SceneCombatActor *actor)
{
    Armor_UpdateAxisChase(actor, 0);
}

void Armor_BehaviorAxisChaseFast(struct SceneCombatActor *actor)
{
    Armor_UpdateAxisChase(actor, 1);
}

void Armor_StartSlowWhiteFade(struct SceneCombatActor *);
void SceneCombatActor_ResetAttackMode(struct SceneCombatActor *);
void SceneCombatActor_ResetDefenseMode(struct SceneCombatActor *);
void Armor_BindPaletteBanks(struct SceneCombatActor *);

/* ARMOR_BEHAVIOR_FORM_CHANGE: the Dual Armor poses, fades to white and comes back in its other
 * element (ARMOR_FLAG_SECOND_FORM, set by the Reset*Mode routines), with the other palette. */
void Armor_UpdateWhiteFadeSequence(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_FORM_POSE))
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                Armor_StartSlowWhiteFade(actor);
                actor->behaviorPhase = 2;
                actor->behaviorCounter = 0;
            }
            break;
        case 2:
            if (actor->behaviorCounter > 15) {
                switch (actor->kind) {
                    case ARMOR_KIND_DUAL:
                    case ARMOR_KIND_DUAL_PLUS:
                        SceneCombatActor_ResetAttackMode(actor);
                        break;
                    case ARMOR_KIND_DUAL_REVERSED:
                    case ARMOR_KIND_DUAL_PLUS_REVERSED:
                        SceneCombatActor_ResetDefenseMode(actor);
                        break;
                }
                Armor_BindPaletteBanks(actor);
                actor->behaviorPhase = 3;
            }
            break;
        case 3:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_FORM_FLASH)) {
                actor->behaviorPhase = 4;
                actor->behaviorCounter = 0;
            }
            break;
        case 4:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* ARMOR_BEHAVIOR_SCRIPTED_TURN (scene command 1): turn to targetHeading, then tell the scene. */
void Armor_UpdateTurnTriggerCompletion(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_StartTurn(actor, actor->targetHeading);
            actor->behaviorPhase++;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                actor->behaviorPhase = ARMOR_PHASE_DONE;
                Trigger_ConsumePending(&actor->messages, 1);
            }
            break;
    }
}

/* ARMOR_BEHAVIOR_SCRIPTED_VISIBILITY (scene command 13): after behaviorCounter frames hide the
 * sprite (behaviorPhase 1) or show it (0), then tell the scene. The dispatcher adds one to
 * behaviorCounter after every call, so a nonzero delay never runs out. */
void DirectionalActor_UpdateVisibilityDelay(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
        case 1:
            if (actor->behaviorCounter) {
                actor->behaviorCounter--;
            } else {
                if (actor->behaviorPhase) {
                    struct AnimSprite *anim = &actor->anim;
                    anim->flags |= 1;
                } else {
                    struct AnimSprite *anim = &actor->anim;
                    anim->flags &= ~1;
                }
                actor->flags &= ~ARMOR_FLAG_SPRITE_MODE;
                actor->behaviorPhase = ARMOR_PHASE_DONE;
                Trigger_ConsumePending(&actor->messages, 1);
            }
            break;
    }
}

void Armor_BehaviorIntroHold(struct SceneCombatActor *actor)
{
    DirectionalActor_TryBeginState(actor, ARMOR_ACTION_INTRO_HOLD);
}

void Armor_BehaviorIntro(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_INTRO) != 0)
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void ActorController_RequestIdleAction(struct SceneCombatActor *);
void Armor_BehaviorApproach(struct SceneCombatActor *);
void Armor_BehaviorFaceAndSwing(struct SceneCombatActor *);
void Armor_BehaviorFaceAndSlam(struct SceneCombatActor *);
void Armor_BehaviorSpin(struct SceneCombatActor *);
void Armor_BehaviorFaceDown(struct SceneCombatActor *);
void Armor_UpdatePairedProjectileAttack(struct SceneCombatActor *);
void Armor_BehaviorLaunchParts(struct SceneCombatActor *);
void Armor_UpdateScriptedAttack(struct SceneCombatActor *);
void Armor_BehaviorGuard(struct SceneCombatActor *);
void Armor_BehaviorGuardHold(struct SceneCombatActor *);
void Armor_BehaviorGuardSilent(struct SceneCombatActor *);
void Armor_BehaviorGuardSlow(struct SceneCombatActor *);
void Armor_BehaviorBreakArmor(struct SceneCombatActor *);
void Armor_BehaviorReset(struct SceneCombatActor *);
void Armor_BehaviorResetFast(struct SceneCombatActor *);
void Armor_BehaviorKnocked(struct SceneCombatActor *);
void Armor_UpdateDeathSequence(struct SceneCombatActor *);
void Armor_BehaviorApproachFast(struct SceneCombatActor *);
void Armor_BehaviorApproachSlow(struct SceneCombatActor *);
void Armor_UpdateTargetFacing(struct SceneCombatActor *);
void Armor_BehaviorFaceAndSlamForward(struct SceneCombatActor *);
void Armor_BehaviorCharge(struct SceneCombatActor *);
void Armor_BehaviorFaceAndRun(struct SceneCombatActor *);
void Armor_BehaviorFaceAndRunScatter(struct SceneCombatActor *);
void Armor_BehaviorApproachScatter(struct SceneCombatActor *);
void Armor_BehaviorCircle(struct SceneCombatActor *);
void Armor_BehaviorCircleScatter(struct SceneCombatActor *);
void Armor_StopAndFinishBehavior(struct SceneCombatActor *);
void Armor_BehaviorRetreat(struct SceneCombatActor *);
void Armor_BehaviorCircleFast(struct SceneCombatActor *);
void Armor_BehaviorApproachFaster(struct SceneCombatActor *);
void Armor_BehaviorCircleFaster(struct SceneCombatActor *);
void Armor_BehaviorApproachTrail(struct SceneCombatActor *);
void Armor_UpdateAlternateDeathSequence(struct SceneCombatActor *);

/* Indexed by enum ArmorBehavior. */
static void *const sArmorBehaviorCallbacks[] = {
    ActorController_RequestIdleAction,
    ActorController_RequestIdleAction,
    Armor_BehaviorApproach,
    Armor_BehaviorFaceAndSwing,
    Armor_BehaviorFaceAndSlam,
    Armor_BehaviorSpin,
    Armor_BehaviorFaceDown,
    Armor_UpdatePairedProjectileAttack,
    Armor_BehaviorLaunchParts,
    Armor_UpdateScriptedAttack,
    Armor_BehaviorGuard,
    Armor_BehaviorGuardHold,
    Armor_BehaviorGuardSilent,
    Armor_BehaviorGuardSlow,
    Armor_BehaviorBreakArmor,
    Armor_BehaviorReset,
    Armor_BehaviorResetFast,
    Armor_BehaviorKnocked,
    Armor_UpdateDeathSequence,
    Armor_BehaviorApproachFast,
    Armor_BehaviorApproachSlow,
    Armor_UpdateTargetFacing,
    Armor_BehaviorFaceAndSlamForward,
    Armor_BehaviorCharge,
    Armor_BehaviorFaceAndRun,
    Armor_BehaviorFaceAndRunScatter,
    Armor_BehaviorApproachScatter,
    Armor_BehaviorCircle,
    Armor_BehaviorCircleScatter,
    Armor_StopAndFinishBehavior,
    Armor_BehaviorRetreat,
    Armor_BehaviorDropParts,
    Armor_BehaviorCircleFast,
    Armor_BehaviorApproachFaster,
    Armor_BehaviorCircleFaster,
    Armor_BehaviorSidestep,
    Armor_UpdateFacingActionSequence,
    Armor_BehaviorAxisChase,
    Armor_BehaviorApproachTrail,
    Armor_BehaviorAxisChaseFast,
    Armor_UpdateAlternateDeathSequence,
    Armor_UpdateWhiteFadeSequence,
    Armor_UpdateTurnTriggerCompletion,
    DirectionalActor_UpdateVisibilityDelay,
    Armor_BehaviorIntroHold,
    Armor_BehaviorIntro,
};

/* Run the behavior, keep circleDelay only while a circling behavior runs, count the frame. */
void Armor_DispatchBehaviorUpdate(struct SceneCombatActor *actor)
{
    Callback_InvokeActor(actor, sArmorBehaviorCallbacks[actor->behavior]);
    switch (actor->behavior) {
        case ARMOR_BEHAVIOR_CIRCLE_FAST:
        case ARMOR_BEHAVIOR_CIRCLE:
        case ARMOR_BEHAVIOR_CIRCLE_SCATTER:
        case ARMOR_BEHAVIOR_CIRCLE_FASTER:
            break;
        default:
            actor->circleDelay = 0;
            break;
    }
    actor->behaviorCounter++;
}

/* Bronze and Iron Armors: within 0xc0 on x and z of the saved position. */
s32 Armor_IsNearSavedPosition(struct SceneCombatActor *actor)
{
    s32 dx = actor->state.anchor.savedPosition.x - actor->body.position.x;
    s32 dz = actor->state.anchor.savedPosition.z - actor->body.position.z;
    s32 near;
    if (dx < 0)
        dx = -dx;
    if (dz < 0)
        dz = -dz;
    near = 0;
    if (dx <= 0xbf && dz <= 0xbf)
        near = 1;
    return near;
}

void Armor_SaveCurrentPosition(struct SceneCombatActor *actor)
{
    actor->state.anchor.savedPosition.x = actor->body.position.x;
    actor->state.anchor.savedPosition.y = actor->body.position.y;
    actor->state.anchor.savedPosition.z = actor->body.position.z;
}

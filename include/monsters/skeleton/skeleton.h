#ifndef GUARD_SKELETON_H
#define GUARD_SKELETON_H
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain.h"
#include "ui/title/actor_animation_controller.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "monsters/scene_actor_init_body.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/chase_actor.h"

/* Slots in the directional actor profile. The hop followup slot is inferred
 * from the three consecutive hop entries in each category. */
enum SkeletonAnimationProfileSlot {
    SKELETON_PROFILE_IDLE = 0,
    SKELETON_PROFILE_WALK = 1,
    SKELETON_PROFILE_TURN = 2,
    SKELETON_PROFILE_STAGGER = 3,
    SKELETON_PROFILE_CONTACT_ATTACK = 5,
    SKELETON_PROFILE_SETTLE_DISPLACEMENT = 6,
    SKELETON_PROFILE_REVIVE = 7,
    SKELETON_PROFILE_FINAL_DEFEAT = 10,
    SKELETON_PROFILE_REACTION = 11,
    SKELETON_PROFILE_RETURN_TO_ROUTE = 12,
    SKELETON_PROFILE_RESTORE = 13,
    SKELETON_PROFILE_HOP = 14,
    SKELETON_PROFILE_HOP_LAND = 15,
    SKELETON_PROFILE_HOP_FOLLOWUP = 16,
    SKELETON_PROFILE_KNOCKBACK = 17,
    SKELETON_PROFILE_HURT_TRANSITION = 18,
    SKELETON_PROFILE_ATTACK_WINDUP = 19,
    SKELETON_PROFILE_ATTACK_START = 20,
    SKELETON_PROFILE_ATTACK_FOLLOW_THROUGH = 21,
    SKELETON_PROFILE_ATTACK_ALTERNATE_RECOVERY = 22,
    SKELETON_PROFILE_ATTACK_RECOVERY = 23,
};

/* First sequence of each directional animation in the Skeleton resource. */
enum SkeletonAnimationSequence {
    SKELETON_ANIM_KNOCKBACK = 0x57,
    SKELETON_ANIM_HURT_TRANSITION = 0x59,
    SKELETON_ANIM_FINAL_DEFEAT = 0x61,

    SKELETON_ANIM_IDLE = 0x00,
    SKELETON_ANIM_WALK = 0x06,
    SKELETON_ANIM_CONTACT_ATTACK = 0x0C,
    SKELETON_ANIM_TURN = 0x18,
    SKELETON_ANIM_HOP = 0x2D,
    SKELETON_ANIM_HOP_LAND = 0x2F,
    SKELETON_ANIM_HOP_FOLLOWUP = 0x31,
    SKELETON_ANIM_REACTION = 0x3F,
    SKELETON_ANIM_SETTLE_DISPLACEMENT = 0x45,
    SKELETON_ANIM_STAGGER = 0x51,
    SKELETON_ANIM_RESTORE = 0x5B,

    SKELETON_GUARD_ANIM_IDLE = 0x02,
    SKELETON_GUARD_ANIM_WALK = 0x08,
    SKELETON_GUARD_ANIM_CONTACT_ATTACK = 0x0E,
    SKELETON_GUARD_ANIM_TURN = 0x1B,
    SKELETON_GUARD_ANIM_HOP = 0x33,
    SKELETON_GUARD_ANIM_HOP_LAND = 0x35,
    SKELETON_GUARD_ANIM_HOP_FOLLOWUP = 0x37,
    SKELETON_GUARD_ANIM_REACTION = 0x41,
    SKELETON_GUARD_ANIM_SETTLE_DISPLACEMENT = 0x49,
    SKELETON_GUARD_ANIM_STAGGER = 0x53,
    SKELETON_GUARD_ANIM_ATTACK_WINDUP = 0x69,
    SKELETON_GUARD_ANIM_ATTACK_START = 0x6B,
    SKELETON_GUARD_ANIM_ATTACK_FOLLOW_THROUGH = 0x6D,
    SKELETON_GUARD_ANIM_ATTACK_ALTERNATE_RECOVERY = 0x6F,
    SKELETON_GUARD_ANIM_ATTACK_RECOVERY = 0x71,
    SKELETON_GUARD_ANIM_RESTORE = 0x5D,

    SKELETON_ARMED_ANIM_IDLE = 0x04,
    SKELETON_ARMED_ANIM_WALK = 0x0A,
    SKELETON_ARMED_ANIM_CONTACT_ATTACK = 0x10,
    SKELETON_ARMED_ANIM_TURN = 0x21,
    SKELETON_ARMED_ANIM_HOP = 0x39,
    SKELETON_ARMED_ANIM_HOP_LAND = 0x3B,
    SKELETON_ARMED_ANIM_HOP_FOLLOWUP = 0x3D,
    SKELETON_ARMED_ANIM_REACTION = 0x43,
    SKELETON_ARMED_ANIM_SETTLE_DISPLACEMENT = 0x4D,
    SKELETON_ARMED_ANIM_REVIVE = 0x4F,
    SKELETON_ARMED_ANIM_STAGGER = 0x55,
    SKELETON_ARMED_ANIM_ATTACK_WINDUP = 0x12,
    SKELETON_ARMED_ANIM_ATTACK_START = 0x14,
    SKELETON_ARMED_ANIM_ATTACK_FOLLOW_THROUGH = 0x16,
    SKELETON_ARMED_ANIM_ATTACK_ALTERNATE_RECOVERY = 0x75,
    SKELETON_ARMED_ANIM_ATTACK_RECOVERY = 0x77,
    SKELETON_ARMED_ANIM_RESTORE = 0x5F,
};

/* Full 0x74C Skeleton allocation; unresolved script roles remain provisional. */
struct Skeleton {
    struct ChaseActor chase;
    struct ContactCollider bodyCollider, attackCollider;
    u16 callScriptId;
    u8 callLimit, callCount;
    u8 collisionDelay, unknown6D1;
    u16 revivalDelay; /* keyword d: hidden-state frames; values above 19999 disable revival. */
    u16 downedExperience, defeatExperience; /* keyword E: temporary and final defeat rewards. */
    u16 timer6D8;
    u8 unknown6DA[2];
    u32 actionFlags;
    u32 distanceThresholds[3];
    u8 unknown6EC[4];
    s16 pursuitTimer, timer6F2, timer6F4, timer6F6;
    u16 parameters6F8[4];
    u8 unknown700[2];
    u8 parameter702;
    u8 attempts; /* distance reactions tried since the last reset */
    u16 actionCooldown; /* Frames until the next timed turn or action. */
    u16 parameter706;
    u32 nearDistance, farDistance; /* target distance bands for the reaction choice */
    struct ContactPosition capturedTargetPosition;
    s32 healthThreshold;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    u16 visibilityFrame; /* Frames elapsed in the visibility flicker transition. */
    u8 unknown74A[2];
};

typedef char SkeletonSize[(sizeof(struct Skeleton) == 0x74C) ? 1 : -1];

enum SkeletonActionFlag {
    SKELETON_ACTION_HOLD_REVIVAL = 2,
    SKELETON_ACTION_DOWN = 0x10,
    SKELETON_ACTION_QUEUE_CONTACT = 0x20,
    SKELETON_ACTION_RESTORE_ARMED = 0x40,
    SKELETON_ACTION_TARGET_TRANSITION = 0x100,
    SKELETON_ACTION_HAS_DEFEAT_PARAM = 0x800, /* optional third value of keyword d */
    SKELETON_ACTION_IMMEDIATE_DEFEAT = 0x1000,
    SKELETON_ACTION_SKIP_TIMEOUT_MASK =
        SKELETON_ACTION_HAS_DEFEAT_PARAM | SKELETON_ACTION_IMMEDIATE_DEFEAT,
    SKELETON_ACTION_ROUTE_STARTED = 0x2000,
    SKELETON_ACTION_SHOW = 0x4000,
    SKELETON_ACTION_HIDE = 0x8000,
    SKELETON_ACTION_KEEP_HIDDEN = 0x10000,
};

/* Inspect the requested actions and return the live flags for later changes.
 * A callback can run between the test and its corresponding update. */
static inline bool8 Skeleton_TestActionFlags(struct Skeleton *skeleton, u32 mask, u32 **actions)
{
    u32 active = skeleton->actionFlags & mask;
    *actions = &skeleton->actionFlags;
    if (active)
        return TRUE;
    return FALSE;
}

void SceneActorScript_TriggerCallOnCount(struct ChaseActor *actor);
u8 SceneActorReaction_IsRangeReady(struct ChaseActor *actor);
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
void Skeleton_UpdateTargetTransition(struct ChaseActor *a);
void Anim_SetDurationScale(void *, u32);
void Anim_SetFrameDurationScale(void *, u32);
u32 NavMesh_ConsumeProbeEvent(void *);
u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);
u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);
void SceneActorApproach_UpdateRange(struct ChaseActor *actor);
s32 SceneActorReaction_TickHiddenResponse(struct ChaseActor *actor);
void SceneActorControl_DispatchControl(void *);
s32 Skeleton_UpdateActionFlags(struct Skeleton *p);
extern u32 gPlayerSlotStatus[4];
void SceneActorPlacement_ConsumeShakeFlags(struct ChaseActor *);
void SceneActorTarget_OnBindingChanged(struct ChaseActor *);
void SceneActorBehavior_ActivatePendingControl(struct ChaseActor *);
s32 SceneActorBehavior_DispatchPendingFlags(struct ChaseActor *);
s32 SceneActorBehavior_UpdateTimersAndContacts(struct ChaseActor *);
void SceneActorMotion_Update(struct ChaseActor *);
s32 SceneActor_UpdateStatus(struct ChaseActor *);
void SceneActorEffects_ReleaseResources(u8 *);
void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);
u32 SceneActorReaction_OnEnemyDefault(void);
void SceneActorReaction_ResolvePlacementDamage(void);
void SceneActorScript_OnCommand(void *actor, const u16 *command);
void SceneActorBehavior_InstallCallbackTables(void *);
void SceneActorTerrain_ReadScriptParameters(void *);
void SceneActorBehavior_InitializeShadow(void *);
void SceneActor_UpdateProfileForCategory(struct ChaseActor *actor);
void SceneActorReaction_ParseOptions(struct ChaseActor *actor);
void SceneActorScript_ReadPParameters(struct ChaseActor *actor);
void SceneActorScript_ReadCallScriptConfig(struct ChaseActor *actor);
void SceneActorControl_InitBehaviorColliders(struct ChaseActor *actor);
void SceneActorMovement_ResolveRoutePosition(void *);
void Skeleton_InitVariantMotion(void *pIn);
void Skeleton_SetMovementControlPreset(struct ChaseActor *actor);
void Skeleton_SetAttackControlTable(void *);
void Skeleton_SetReactionControlTable(void *);
s32 Skeleton_Update(struct Skeleton *actor);
u16 SceneActorReaction_SelectTileParameter(struct ChaseActor *actor);
void Skeleton_TurnTowardRouteFacing(struct ChaseActor *a);
void Skeleton_UpdateInactiveState(u8 *p);
void Skeleton_UpdateIdleState(u8 *p);
void Skeleton_ConvergeDisplacedPosition(struct ChaseActor *actor);
void Skeleton_UpdateDefeat(struct ChaseActor *);
u8 SceneActorTarget_UpdateTrackedContact(void *);
void Skeleton_UpdateReactionTransition(u8 *s, s32 arg);
s32 SceneActorTarget_ResolvePendingObjectSkeleton(struct ChaseActor *actor);
void SceneActorPlacement_ResetStateThree(void);
void Skeleton_UpdateDownedState(struct ChaseActor *, s32);
void SceneActorReaction_ReturnToRouteEntry(struct ChaseActor *actor, s32 frame);
void SceneActorReaction_BeginTargetRecovery(void);
void Skeleton_ResetRouteReaction(struct ChaseActor *actor);
void SceneActorReaction_UpdateGate(struct ChaseActor *p);
void Skeleton_RestorePursuitRoute(struct ChaseActor *actor);
u8 Skeleton_ReactToContact(struct Skeleton *actor);
void SceneActorReaction_SinkThenDefeat(struct ChaseActor *actor, s32 frame);
void Skeleton_BeginKnockedFlight(struct ChaseActor *input);
void SceneActorReaction_TickHiddenTimeout(struct ChaseActor *p, s32 elapsed);
s32 Skeleton_UpdateBehaviorCallbacks(struct ChaseActor *p);
u32 Skeleton_Destroy(struct Skeleton *actor);
s32 Skeleton_Init(void *object);
extern s16 gSineTable[];
void Skeleton_UpdateProbeApproach(struct Skeleton *actor);
void Skeleton_UpdateEntryPhase(struct Skeleton *actor);
void Skeleton_UpdateEntryRecoveryPhase(struct Skeleton *actor);
void Skeleton_Create(void);
u32 Actor_StepTowardTargetAxis(struct ChaseActor *obj, struct ActorSprite *target, u32 nearX,
                               u32 nearZ, s32 speed);
s32 SceneActorTerrain_CompareNeighborHeight(s32 cell, s32 height, s32 direction);
void Skeleton_StepPosition(struct ContactPosition *position, s32 n);
u8 SceneActorRegistry_LinkActor(struct ChaseActor *);
void SceneActorPlacement_HideActor(struct ChaseActor *, s32);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
static inline void Skeleton_SetState(struct ChaseActor *actor, u32 state, u32 phase, u32 behavior)
{
    actor->base.state2A8 = state;
    actor->base.phase2A9 = phase;
    actor->base.behavior2AA = behavior;
    actor->base.counter2AC = 0;
    actor->base.field2B1 = 1;
}
static inline void Skeleton_ReturnToBehavior(struct ChaseActor *actor, u32 behavior)
{
    actor->base.state2A8 = 0;
    actor->base.phase2A9 = 0;
    actor->base.behavior2AA = behavior;
    actor->base.counter2AC = 0;
    actor->base.field2B1 = 1;
}
#endif

#ifndef GUARD_GHOUL_H
#define GUARD_GHOUL_H

#include "scene/actor/scene_actor_reset.h"
#include "npc/manager/scene_actor_animation.h"
#include "engine/video/display_sequence.h"
#include "monsters/chase_actor.h"

enum GhoulProbeApproachStep {
    GHOUL_STEP_UNIT = 0x40,
    GHOUL_PROBE_APPROACH_STEP_DIVISOR = 6,
};

enum GhoulDiscFlag {
    GHOUL_DISC_RETREAT_READY = 2, /* Set once the approach probe completes. */
};

/* Ghoul's allocation shares the actor prefix through the pursuit group.
 * The species parameters and flag meanings are tentative. */
struct Ghoul {
    struct ChaseActor chase;
    u16 delayedScript;
    u8 scriptDelay, scriptElapsed;
    u16 discFlags;
    u16 unknown62A;
    struct ContactPosition discTargets[2];
    u16 discCooldown;  /* frames to the next throw allowed; Ghoul_TickCooldown counts it down */
    u16 discInterval;  /* keyword 'P' third value: discCooldown after each throw (measured 120) */
    /* keyword 'P' first value (default 120; 80 in room 3917): frames a thrown disc stays on the
     * ground before it blinks out (SunDiscPool_SpawnDisc stores it as the disc timer, which
     * SunDiscEffect_Update, pool state 3, counts down); read, not measured */
    u8 discGroundTime;
    u8 unknown641[7];
    u16 routeDelay;
    u16 recoveryDelay; /* keyword 'P' second value (default 120): frames after a throw before the pursuit */
    struct ChaseRouteProbe routeBounds;
    struct ContactPosition routePosition;
};

static inline struct ContactPosition *Ghoul_InitialDiscTarget(struct Ghoul *context)
{
    return context->discTargets;
}

void Ghoul_OnAttackCollision(struct ContactCollider *, struct ContactCollider *,
                             struct ChaseActor *);
void Ghoul_OnBodyCollision(struct ContactCollider *, struct ContactCollider *, struct ChaseActor *);
void Ghoul_UpdateAimedDiscThrow(struct ChaseActor *);
void Ghoul_UpdateIdleState(struct ChaseActor *);
void Ghoul_UpdateStandingState(struct ChaseActor *);
void Ghoul_TurnTowardRoute(struct ChaseActor *);
void Ghoul_UpdateDowned(struct ChaseActor *, s32);
void Ghoul_GetUp(struct ChaseActor *, s32);
void Ghoul_RiseAfterHiding(struct ChaseActor *, s32, u32);

void Ghoul_UpdateDisplacementRecovery(struct ChaseActor *actor, s32 frame);
void Ghoul_UpdateDiscThrow(struct ChaseActor *actor);
void Ghoul_UpdateScriptedAction(struct ChaseActor *obj);
void Ghoul_ResumeDelayedChase(struct ChaseActor *actor);
void Ghoul_SetBehaviorHandlers(struct ChaseActor *actor);
void Ghoul_UpdateProbeApproach(struct ChaseActor *actor);
void SceneActorControl_RestartOrAdvance(struct ChaseActor *actor);
void Ghoul_WaitForRouteResult(struct ChaseActor *actor);
void Ghoul_SetActionHandlers(struct ChaseActor *actor);
void Ghoul_UpdateAimedDiscControl(struct ChaseActor *actor);
void Ghoul_SetSpecialHandlers(struct ChaseActor *actor);
void Ghoul_EnterIdleControl(struct ChaseActor *actor);
void Ghoul_RefreshMotionRoute(struct ChaseActor *actor);
void Ghoul_ResumeContactRoute(struct ChaseActor *actor);
void Ghoul_InitCollision(struct ChaseActor *actor);
void Ghoul_ResetRouteState(struct ChaseActor *actor);
void Ghoul_OnLifecycleEvent(void);
void Ghoul_BindProfile(struct ChaseActor *actor);
u32 Ghoul_GetAnimationEvent(void *object);
void Ghoul_TickCooldown(struct ChaseActor *actor);
void Ghoul_SelectRandomRoutePoint(struct ChaseActor *actor);
void Ghoul_SelectRetreatRoutePoint(struct ChaseActor *actor);
void Ghoul_BeginAlternateRoute(struct ChaseActor *actor);
void Ghoul_ReadDelayedScript(struct ChaseActor *actor);
void Ghoul_TickDelayedScript(struct ChaseActor *actor);
u8 Ghoul_ReactToContact(struct ChaseActor *actor);
s32 Ghoul_ResumePendingRoute(struct ChaseActor *actor);
u32 Ghoul_UpdateCooldown(struct ChaseActor *actor);
void Ghoul_UpdateSpecialActionControl(struct ChaseActor *actor);
void Ghoul_UpdateAnimationElevenControl(struct ChaseActor *actor);
void Ghoul_UpdateAttackControl(struct ChaseActor *actor);
void Ghoul_SetBehaviorTable(struct ChaseActor *actor);
s32 Ghoul_Update(struct ChaseActor *actor);
u32 Ghoul_OnMessage(struct ChaseActor *actor);
u32 Ghoul_Destroy(struct ChaseActor *actor);
s32 Ghoul_Init(void *object);
void Ghoul_Create(void);

u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
void SceneActorReaction_PlayAnimationBUntilComplete(void);

#endif

#ifndef GUARD_VORN_AI_H
#define GUARD_VORN_AI_H

#include "monsters/vorn/vorn.h"

/* What Vorn's think file (vonthk.c) shares with its common file (voncom.c). */

void Vorn_SelectRecoveryAction(struct Vorn *actor, const u8 *unusedTable, u32 unusedCue);
void Vorn_BeginResponsePursuit(struct Vorn *, u32, const void *, u32);
void Vorn_UpdatePursuitWait(void);
void Vorn_UpdatePursuitDistance(void);
void Vorn_InitSpecialActionTable(struct ChaseActor *actor);
void Vorn_InitAttackActionTable(struct ChaseActor *actor);
void Vorn_InitReactionActionTable(struct ChaseActor *actor);
u32 Vorn_SelectRetreatRoute(struct ChaseActor *actor, u32 reset);
void Vorn_InitScriptCallback(struct Vorn *p);
void Vorn_InitActionCooldown(struct Vorn *p);
void Vorn_InitTimedAction(struct Vorn *p);
void Vorn_TryUphillRoute(struct ChaseActor *actor);
u8 Vorn_BeginPursuitRoute(struct Vorn *actor, u32 reset);
void SceneActorPhase_TryBeginSpecialMotion(struct ChaseActor *actor);
s32 SceneActor_TryLaunchItem13(struct Vorn *p);
void SceneActor_TickRandomReaction(struct ChaseActor *actor);
void SceneActor_SelectDistantRoutePoint(struct Vorn *p, struct ContactPosition *out,
                                        struct ContactPosition *origin, s32 limit);
void SceneActorMovement_ResolveRoutePosition(void *);
u8 SceneActor_IsFacingNearbyTarget(struct Vorn *);
s32 Callback_InvokeActor(void *, void *);
void SceneActorReaction_BeginSideStep(void);
s32 Script_GetKeywordValue(s32, s32);
void Sound_PlaySong(u32);
u8 *Path_GetPointData(void *);
s32 Mod(s32, s32);
void SceneActorControl_OnIdle(u8 *);

static inline void SelectPursuit(struct ChaseActor *a, void *cb, u32 mode)
{
    void *callback = cb;
    u32 zero = 0;
    u32 kind = mode;
    a->base.pendingControl = (u32)callback;
    a->base.pendingControlData = zero;
    a->base.pendingControlRelease = zero;
    a->base.pendingControlKind = kind;
    a->base.pendingControlFlags = 1;
}

static inline u8 TestContext(struct Vorn *context, u32 mask, u16 **out)
{
    u16 *field = &context->runFlags;
    u32 value = *field & mask;
    *out = field;
    if (value)
        return 1;
    return 0;
}

static inline u8 active(struct Vorn *p)
{
    u32 mask = VORN_RUN_WITH_ITEM;
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline u32 blocked(struct ChaseActor *p)
{
    return SceneActorContact_MotionFlags(p, 0xe33f);
}

static inline u8 ContextFlags(struct Vorn *p, u32 mask, u16 **out)
{
    u16 *field = &p->runFlags;
    u32 value = *field & mask;
    *out = field;
    if (value)
        return 1;
    return 0;
}

static inline void Chase_SetState_1(struct ChaseActor *actor, u32 s, u32 p)
{
    actor->base.state = s;
    actor->base.phase = p;
    actor->base.behavior = 0;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}

#endif /* GUARD_VORN_AI_H */

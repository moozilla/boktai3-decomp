#include "npc/otenko/otenko_actor.h"

void Actor_OnHiddenIdleUpdate(void *unused, void *);
void Actor_OnIdleUpdate(void *unused, void *);
void Actor_UpdateWalkToPosition(void *unused, void *);
void Actor_UpdateTurnToAngle(void *unused, void *);
void Actor_OnDescendingFadeUpdate(void *unused, void *, int ticks);
void Actor_OnRisingFadeUpdate(void *unused, void *, int ticks);
void Actor_OnConfiguredAnimationUpdate(void *unused, void *);
void Actor_OnPathFollowUpdate(void *unused, void *);
void Actor_UpdateTargetFacing(void *, void *);
void Actor_OnTimedIdleUpdate(void *unused, void *, int ticks);
void Actor_UpdateNavigationWalk(void *unused, void *);
void Actor_UpdateNavigationStep(void *unused, void *);
void SceneActorAnimation_UpdateRouteWalk(void *unused, void *);
void Otenko_UpdateScriptedAnimation4(void *ctx, struct OtenkoActor *npc);
void Otenko_UpdateStopped(void *unused, struct OtenkoActor *npc);
void Otenko_FollowSceneTarget(void *, struct OtenkoActor *npc);
void Otenko_UpdateTransitionFade(void *ctx, struct OtenkoActor *npc, s32 tick);
void Otenko_UpdateAnimation7PaletteFade(void *ctx, struct OtenkoActor *npc, s32 tick);
void Actor_UpdateRunToPosition(void *unused, void *);
void Otenko_UpdateDashSlide(void *ctx, struct OtenkoActor *npc);
void Otenko_UpdateDescendingDash(void *ctx, struct OtenkoActor *npc, s32 tick);
void Otenko_PlayAnimation12(void *context, struct OtenkoActor *npc);
void Otenko_UpdateParticleDisappearance(void *ctx, struct OtenkoActor *npc, s32 tick);
void Otenko_UpdateRisingToTerrain(void *ctx, struct OtenkoActor *npc, s32 tick);
void Otenko_PlayAnimation14Once(void *unused, struct OtenkoActor *p);
void Otenko_UpdateTurnInPlace(void *ctx, struct OtenkoActor *npc);
void Otenko_UpdateAnimationEight(void *context, struct OtenkoActor *npc);
void Otenko_UpdateBlinkWithCallback(void *ctx, struct OtenkoActor *npc);
void Otenko_UpdateBlinkPhase(void *unused, struct OtenkoActor *npc);
void Otenko_UpdateBlinkOut(void *context, struct OtenkoActor *npc, u32 tick);
void Otenko_UpdateProjectedVisible(void *unused, struct OtenkoActor *npc);
void Otenko_UpdateProjectedIdle(void *unused, struct OtenkoActor *npc);
void Otenko_UpdateProjectedMove(void *ctx, struct OtenkoActor *npc, s32 tick);
static void *sOtenkoStateEntries[] = {
    NULL,
    Actor_OnHiddenIdleUpdate,
    Actor_OnIdleUpdate,
    Actor_UpdateWalkToPosition,
    Actor_UpdateTurnToAngle,
    Actor_OnDescendingFadeUpdate,
    Actor_OnRisingFadeUpdate,
    Actor_OnConfiguredAnimationUpdate,
    Actor_OnPathFollowUpdate,
    Actor_UpdateTargetFacing,
    Actor_OnTimedIdleUpdate,
    Actor_UpdateNavigationWalk,
    Actor_UpdateNavigationStep,
    SceneActorAnimation_UpdateRouteWalk,
    Otenko_UpdateScriptedAnimation4,
    Otenko_UpdateStopped,
    Otenko_FollowSceneTarget,
    Otenko_UpdateTransitionFade,
    Otenko_UpdateAnimation7PaletteFade,
    Actor_UpdateRunToPosition,
    Otenko_UpdateDashSlide,
    Otenko_UpdateDescendingDash,
    Otenko_PlayAnimation12,
    Otenko_UpdateParticleDisappearance,
    Otenko_UpdateRisingToTerrain,
    Otenko_PlayAnimation14Once,
    Otenko_UpdateTurnInPlace,
    Otenko_UpdateAnimationEight,
    Otenko_UpdateBlinkWithCallback,
    Otenko_UpdateBlinkPhase,
    Otenko_UpdateBlinkOut,
    Otenko_UpdateProjectedVisible,
    Otenko_UpdateProjectedIdle,
    Otenko_UpdateProjectedMove,
};

s32 Otenko_OnStateChange(struct OtenkoActor *p)
{
    s32 result;
    if (p->nextState >= 1 && p->nextState <= 0x22) {
        void (*callback)(void) = (void (*)(void))sOtenkoStateEntries[p->nextState];
        p->prevState = p->nextState;
        p->stateCallback = callback;
        p->stateFrame = 0;
        p->animationEntered = 1;
        p->animationPhase = 0;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

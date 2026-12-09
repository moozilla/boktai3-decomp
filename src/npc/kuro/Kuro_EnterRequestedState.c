#include "global.h"
#include "npc/story_character/state_actor.h"
#include "npc/manager/scene_actor_lifecycle.h"
void Actor_OnHiddenIdleUpdate(void *, struct SceneActor *);
void Kuro_EnterIdleFacing(void *, struct StateActor *);
void Kuro_UpdateWalkToTarget(void *, struct SceneActor *);
void Kuro_TurnTowardAngle(void *, struct StateActor *);
void Actor_OnDescendingFadeUpdate(void *, struct SceneActor *, int);
void Actor_OnRisingFadeUpdate(void *, struct SceneActor *, int);
void Actor_OnConfiguredAnimationUpdate(void *, struct SceneActor *);
void Actor_OnPathFollowUpdate(void *, struct SceneActor *);
struct Context;
struct Npc;
void Kuro_UpdateTargetFacing(struct Context *, struct Npc *);
void Actor_OnTimedIdleUpdate(void *, struct SceneActor *, int);
void Actor_UpdateNavigationWalk(void *, struct SceneActor *);
void Actor_UpdateNavigationStep(void *, struct SceneActor *);
void SceneActorAnimation_UpdateRouteWalk(void *, struct SceneActor *);
void Kuro_UpdateRunToTarget(void *, struct SceneActor *);
void Kuro_UpdateState15Animation(void *, struct SceneActor *);
void Kuro_UpdateState16Animation(void *, struct SceneActor *);
void Kuro_UpdateState17Animation(void *, struct SceneActor *);
void Kuro_UpdateState17AnimationA(void);
void Kuro_UpdateJumpToTarget(void *, struct SceneActor *);
void Kuro_UpdateArcMove(void *, struct SceneActor *);
void Kuro_OscillatePaletteBlend(void *, struct StateActor *, s32);
void Kuro_UpdateAnimationSequence(void *, struct StateActor *);
void Kuro_UpdateState17AnimationB(void *, struct SceneActor *, s32);
static void (*sKuroStateEntries[])() = {
    NULL,
    Actor_OnHiddenIdleUpdate,
    Kuro_EnterIdleFacing,
    Kuro_UpdateWalkToTarget,
    Kuro_TurnTowardAngle,
    Actor_OnDescendingFadeUpdate,
    Actor_OnRisingFadeUpdate,
    Actor_OnConfiguredAnimationUpdate,
    Actor_OnPathFollowUpdate,
    Kuro_UpdateTargetFacing,
    Actor_OnTimedIdleUpdate,
    Actor_UpdateNavigationWalk,
    Actor_UpdateNavigationStep,
    SceneActorAnimation_UpdateRouteWalk,
    Kuro_UpdateRunToTarget,
    Kuro_UpdateState15Animation,
    Kuro_UpdateState16Animation,
    Kuro_UpdateState17Animation,
    Kuro_UpdateState17AnimationA,
    Kuro_UpdateJumpToTarget,
    Kuro_UpdateArcMove,
    Kuro_OscillatePaletteBlend,
    Kuro_UpdateAnimationSequence,
    Kuro_UpdateState17AnimationB,
};
void *ActorAttachment_UpdateFromDescriptor(void *, void *, int, int, void *, int, int, int);
s32 Kuro_EnterRequestedState(struct StateActor *p)
{
    struct StateActorTag *tag = &p->tag;
    s32 result;
    if (p->nextState >= 1 && p->nextState <= 24) {
        void (*callback)(void) = sKuroStateEntries[p->nextState];
        p->prevState = p->nextState;
        p->stateCallback.raw = callback;
        p->stateFrame = 0;
        p->enter = 1;
        p->phase = 0;
        tag->attachment = ActorAttachment_UpdateFromDescriptor(tag->attachment, p->motion, 2, 0x7F,
                                                               0, 0, 0x80, 0);
        tag->field4 = 0;
        tag->field6 = 1;
        tag->state.word = 0;
        result = 1;
    } else
        result = 0;
    return result;
}

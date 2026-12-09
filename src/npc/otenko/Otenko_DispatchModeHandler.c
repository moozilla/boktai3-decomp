#include "npc/otenko/otenko_actor.h"

void SceneCharacter_UpdateIdleState(u32 a, void *);
void SceneCharacter_UpdateStandState(u32 a, void *);
void SceneCharacter_UpdateOneShotActionState(void *unused, void *);
void SceneCharacter_UpdateTurnState(void *unused, void *);
void SceneCharacter_UpdateAlternateOneShotActionState(void *unused, void *);
void SceneCharacter_UpdateStopState(void *unused, void *);
void SceneCharacter_UpdateProximityWaitState(void *, void *);
void SceneCharacter_UpdatePathWaitState(void *, void *);
void SceneCharacter_UpdatePathTurnState(void *, void *);
void SceneCharacter_UpdatePathActionState(void *, void *);
void SceneCharacter_UpdateTargetProximityState(void *, void *);
void SceneCharacter_UpdateTetherReactionState(u8 *a, void *);
void SceneCharacter_UpdatePhaseReactionState(u8 *a, void *);
void SceneCharacter_UpdatePhaseTransitionState(void *, void *);
void SceneCharacter_UpdatePhaseWindowWaitState(void *, void *);
void SceneCharacter_UpdatePathResumeState(void *, void *);
void Otenko_UpdateAnimation14(void *ctx, void *);
void Otenko_UpdateAnimation15(void *context, void *);
void Otenko_EnterTriggeredMode(void *context, void *);
void Otenko_UpdateAnimation17(void *context, void *);
void Otenko_UpdateAnimation18(void *ctx, void *);
void Otenko_UpdateAnimation19(void *context, void *);
void Otenko_UpdateAnimation3AtCurrentPosition(void *context, void *);
void Otenko_UpdateAnimation20(void *context, void *);
void Otenko_UpdateAnimation21(void *context, void *);
void Otenko_UpdateAnimation22(void *context, void *);
void Otenko_UpdateAnimation23(void *context, void *);
void Otenko_UpdateAnimation24(void *context, void *);
void Otenko_UpdateAnimation25(void *context, void *);
void Otenko_UpdateAnimation26(void *context, void *);
void Otenko_UpdateAnimation27(void *context, void *);
void Otenko_UpdateAnimation28(void *context, void *);
void Otenko_EnterState29(void *context, void *);
void Otenko_EnterState30(void *context, void *);
void Otenko_UpdateState31(void *context, void *);
void Otenko_UpdateState32(void *context, void *);
void Otenko_UpdateState33(void *context, void *);
void *gOtenkoModeHandlers[] = {
    SceneCharacter_UpdateIdleState,
    SceneCharacter_UpdateStandState,
    SceneCharacter_UpdateOneShotActionState,
    SceneCharacter_UpdateTurnState,
    SceneCharacter_UpdateAlternateOneShotActionState,
    SceneCharacter_UpdateStopState,
    SceneCharacter_UpdateProximityWaitState,
    SceneCharacter_UpdatePathWaitState,
    SceneCharacter_UpdatePathTurnState,
    SceneCharacter_UpdatePathActionState,
    SceneCharacter_UpdateTargetProximityState,
    SceneCharacter_UpdateTetherReactionState,
    SceneCharacter_UpdatePhaseReactionState,
    SceneCharacter_UpdatePhaseTransitionState,
    SceneCharacter_UpdatePhaseWindowWaitState,
    SceneCharacter_UpdatePathResumeState,
    Otenko_UpdateAnimation14,
    Otenko_UpdateAnimation15,
    Otenko_EnterTriggeredMode,
    Otenko_UpdateAnimation17,
    Otenko_UpdateAnimation18,
    Otenko_UpdateAnimation19,
    Otenko_UpdateAnimation3AtCurrentPosition,
    Otenko_UpdateAnimation20,
    Otenko_UpdateAnimation21,
    Otenko_UpdateAnimation22,
    Otenko_UpdateAnimation23,
    Otenko_UpdateAnimation24,
    Otenko_UpdateAnimation25,
    Otenko_UpdateAnimation26,
    Otenko_UpdateAnimation27,
    Otenko_UpdateAnimation28,
    Otenko_EnterState29,
    Otenko_EnterState30,
    Otenko_UpdateState31,
    Otenko_UpdateState32,
    Otenko_UpdateState33,
};

void Otenko_DispatchModeHandler(void *context, struct OtenkoActor *npc)
{
    sub_08249240(context, npc, gOtenkoModeHandlers[npc->state]);
}

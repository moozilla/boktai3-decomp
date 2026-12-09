#include "npc/story_character/state_actor.h"
#include "npc/manager/scene_actor_lifecycle.h"

void SceneCharacter_UpdateIdleState(u32, struct SceneActor *);
void SceneCharacter_UpdateStandState(u32, struct SceneActor *);
void SceneCharacter_UpdateOneShotActionState(void *, struct SceneActor *);
void SceneCharacter_UpdateTurnState(void *, struct SceneActor *);
void SceneCharacter_UpdateAlternateOneShotActionState(void *, struct SceneActor *);
void SceneCharacter_UpdateStopState(void *, struct SceneActor *);
void SceneCharacter_UpdateProximityWaitState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdatePathWaitState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdatePathTurnState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdatePathActionState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdateTargetProximityState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdateTetherReactionState(u8 *, struct SceneActor *);
void SceneCharacter_UpdatePhaseReactionState(u8 *, struct SceneActor *);
void SceneCharacter_UpdatePhaseTransitionState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdatePhaseWindowWaitState(struct SceneActorManager *, struct SceneActor *);
void SceneCharacter_UpdatePathResumeState(struct SceneActorManager *, struct SceneActor *);
void Kuro_UpdateMode16();
void Kuro_SetTargetToCurrentPosition(void *, struct StateActor *);
void Kuro_UpdateMode18(void *, struct StateActor *);
void Kuro_UpdateMode19(void *, struct StateActor *);
void Kuro_UpdateMode20();
void Kuro_UpdateMode21(void *, struct StateActor *);
void Kuro_UpdateMode22();
void Kuro_UpdateMode23();
void Kuro_UpdateMode24();
void Kuro_UpdateMode25();
void Kuro_UpdateMode26(void *, struct StateActor *);
static void (*sKuroModeHandlers[])() = {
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
    Kuro_UpdateMode16,
    Kuro_SetTargetToCurrentPosition,
    Kuro_UpdateMode18,
    Kuro_UpdateMode19,
    Kuro_UpdateMode20,
    Kuro_UpdateMode21,
    Kuro_UpdateMode22,
    Kuro_UpdateMode23,
    Kuro_UpdateMode24,
    Kuro_UpdateMode25,
    Kuro_UpdateMode26,
};

void Kuro_DispatchMode(void *ctx, struct StateActor *actor)
{
    sKuroModeHandlers[actor->state](ctx, actor);
}

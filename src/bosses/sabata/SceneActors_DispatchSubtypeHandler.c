#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void ActorEffect_UpdateIdleScript(void *);
void SceneActors_UpdateTransitionToState14(void *);
void SceneActors_UpdateTransitionToState15(void *);
void SceneActors_UpdateTransitionToState16(void *);
static void *sSabataSubtypeHandlers[] = {
    ActorEffect_UpdateIdleScript,
    SceneActors_UpdateTransitionToState14,
    SceneActors_UpdateTransitionToState15,
    SceneActors_UpdateTransitionToState16,
};
s32 Callback_InvokeActor(void *, void *);
void SceneActors_DispatchSubtypeHandler(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataSubtypeHandlers[p->variant]);
}

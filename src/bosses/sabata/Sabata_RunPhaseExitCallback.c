#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void SceneActors_DispatchSubtypeHandler(struct SabataActorState *p);
static void *sSabataPhaseExitHandlers[] = {
    SceneActors_DispatchSubtypeHandler,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunPhaseExitCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataPhaseExitHandlers[p->phase]);
}

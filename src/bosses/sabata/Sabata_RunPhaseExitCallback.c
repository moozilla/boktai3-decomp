#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void SceneActors_DispatchSubtypeHandler(struct Sabata *p);
static void *sSabataPhaseExitHandlers[] = {
    SceneActors_DispatchSubtypeHandler,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunPhaseExitCallback(struct Sabata *p)
{
    Callback_InvokeActor(p, sSabataPhaseExitHandlers[p->base.actionIndex]);
}

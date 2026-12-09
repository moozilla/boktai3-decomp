#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
static u32 sSabataSubtypeHandlers[] = {0x817B3ED, 0x817B4B5, 0x817B505, 0x817B555};
void Callback_InvokeActor(void *, u32);
void SceneActors_DispatchSubtypeHandler(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataSubtypeHandlers[p->variant]);
}

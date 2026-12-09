#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
static u32 sSabataPhaseExitHandlers[] = {0x817B5A5};
void Callback_InvokeActor(void *, u32);
void Sabata_RunPhaseExitCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataPhaseExitHandlers[p->phase]);
}

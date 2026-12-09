#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
static u32 sSabataPhaseEntryHandlers[] = {0x817D531};
void Callback_InvokeActor(void *, u32);
void Sabata_RunPhaseEntryCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataPhaseEntryHandlers[p->phase]);
}

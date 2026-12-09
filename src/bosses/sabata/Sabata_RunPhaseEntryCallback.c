#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gSabataPhaseEntryHandlers[];
void Callback_InvokeActor(void *, u32);
void Sabata_RunPhaseEntryCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gSabataPhaseEntryHandlers[p->phase]);
}

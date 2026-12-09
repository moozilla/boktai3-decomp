#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gSabataPhaseExitHandlers[];
void Callback_InvokeActor(void *, u32);
void Sabata_RunPhaseExitCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gSabataPhaseExitHandlers[p->phase]);
}

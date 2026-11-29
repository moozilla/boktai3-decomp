#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gUnk_08611CC0[];
void Callback_InvokeActor(void *, u32);
void Sabata_RunPhaseExitCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gUnk_08611CC0[p->phase]);
}

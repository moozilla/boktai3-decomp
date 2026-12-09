#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
extern const u32 gSabataVariantHandlers[];
void Callback_InvokeActor(void *, u32);
void Sabata_RunVariantCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, gSabataVariantHandlers[p->variant]);
}

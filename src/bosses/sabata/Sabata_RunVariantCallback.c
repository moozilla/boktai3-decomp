#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
static u32 sSabataVariantHandlers[] = {0x817C359, 0x817C391, 0x817C1B9, 0x817C319};
void Callback_InvokeActor(void *, u32);
void Sabata_RunVariantCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataVariantHandlers[p->variant]);
}

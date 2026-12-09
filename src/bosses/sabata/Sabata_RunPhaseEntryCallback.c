#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void Sabata_RunVariantCallback(struct SabataActorState *p);
static void *sSabataPhaseEntryHandlers[] = {
    Sabata_RunVariantCallback,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunPhaseEntryCallback(struct SabataActorState *p)
{
    Callback_InvokeActor(p, sSabataPhaseEntryHandlers[p->phase]);
}

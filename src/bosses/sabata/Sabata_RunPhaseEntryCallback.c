#include "global.h"
#include "bosses/sabata/sabata_actor_state.h"
void Sabata_RunVariantCallback(struct Sabata *p);
static void *sSabataPhaseEntryHandlers[] = {
    Sabata_RunVariantCallback,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunPhaseEntryCallback(struct Sabata *p)
{
    Callback_InvokeActor(p, sSabataPhaseEntryHandlers[p->base.actionIndex]);
}

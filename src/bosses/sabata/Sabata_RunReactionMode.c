#include "global.h"
#include "bosses/sabata/sabata.h"
void Sabata_RunReactionStep(struct Sabata *p);
static void *sSabataPhaseEntryHandlers[] = {
    Sabata_RunReactionStep,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunReactionMode(struct Sabata *p)
{
    Callback_InvokeActor(p, sSabataPhaseEntryHandlers[p->base.actionIndex]);
}

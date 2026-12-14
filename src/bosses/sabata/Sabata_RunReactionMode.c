#include "global.h"
#include "bosses/sabata/sabata.h"
void Sabata_RunReactionStep(struct Sabata *p);
static void *sSabataPhaseEntryHandlers[] = {
    Sabata_RunReactionStep,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunReactionMode(struct Sabata *sabata)
{
    Callback_InvokeActor(sabata, sSabataPhaseEntryHandlers[sabata->base.actionIndex]);
}

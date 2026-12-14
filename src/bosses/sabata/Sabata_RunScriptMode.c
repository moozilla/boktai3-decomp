#include "global.h"
#include "bosses/sabata/sabata.h"
void Sabata_RunScriptStep(struct Sabata *p);
static void *sSabataPhaseExitHandlers[] = {
    Sabata_RunScriptStep,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunScriptMode(struct Sabata *sabata)
{
    Callback_InvokeActor(sabata, sSabataPhaseExitHandlers[sabata->base.actionIndex]);
}

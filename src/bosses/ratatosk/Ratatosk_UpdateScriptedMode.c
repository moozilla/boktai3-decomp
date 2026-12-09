#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

extern void *const gRatatoskScriptedModeHandlers[];
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateScriptedMode(struct Ratatosk *p)
{
    Callback_InvokeActor(p, gRatatoskScriptedModeHandlers[p->actionIndex]);
}

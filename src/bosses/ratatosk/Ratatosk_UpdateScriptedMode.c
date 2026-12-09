#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateScriptedState(struct Ratatosk *);
static void (*sRatatoskScriptedModeHandlers[])(struct Ratatosk *) = {
    Ratatosk_UpdateScriptedState,
};
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateScriptedMode(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskScriptedModeHandlers[p->actionIndex]);
}

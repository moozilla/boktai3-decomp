#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
extern const u32 gRatatoskScriptedStateHandlers[];
void Callback_InvokeActor(void *, u32);
void Ratatosk_UpdateScriptedState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, gRatatoskScriptedStateHandlers[p->actionPhase]);
}

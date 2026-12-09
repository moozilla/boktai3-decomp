#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

extern void *const gRatatoskInactiveStateHandlers[];
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateInactiveState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, gRatatoskInactiveStateHandlers[p->actionPhase]);
}

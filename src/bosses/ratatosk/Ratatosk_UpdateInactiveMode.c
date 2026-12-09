#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

extern void *const gRatatoskInactiveModeHandlers[];
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateInactiveMode(struct Ratatosk *p)
{
    Callback_InvokeActor(p, gRatatoskInactiveModeHandlers[p->actionIndex]);
}

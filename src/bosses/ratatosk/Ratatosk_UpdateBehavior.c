#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

extern void *const gRatatoskBehaviorHandlers[];
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateBehavior(struct Ratatosk *p)
{
    p->behaviorFlag = 0;
    Callback_InvokeActor(p, gRatatoskBehaviorHandlers[p->actionMode]);
}

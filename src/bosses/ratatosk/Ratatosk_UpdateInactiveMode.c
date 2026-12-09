#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateInactiveState(struct Ratatosk *);
static void (*sRatatoskInactiveModeHandlers[])(struct Ratatosk *) = {
    Ratatosk_UpdateInactiveState,
};
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateInactiveMode(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskInactiveModeHandlers[p->actionIndex]);
}

#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateCombatMode(struct Ratatosk *);
void Ratatosk_UpdateInactiveMode(struct Ratatosk *);
void Ratatosk_UpdateScriptedMode(struct Ratatosk *);
static void (*sRatatoskBehaviorHandlers[])(struct Ratatosk *) = {
    Ratatosk_UpdateCombatMode,
    Ratatosk_UpdateInactiveMode,
    Ratatosk_UpdateScriptedMode,
};
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateBehavior(struct Ratatosk *p)
{
    p->behaviorFlag = 0;
    Callback_InvokeActor(p, sRatatoskBehaviorHandlers[p->actionMode]);
}

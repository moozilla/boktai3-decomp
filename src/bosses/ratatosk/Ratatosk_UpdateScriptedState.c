#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
extern const u32 gUnk_08613EA8[];
void Callback_InvokeActor(void *, u32);
void Ratatosk_UpdateScriptedState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, gUnk_08613EA8[p->actionPhase]);
}

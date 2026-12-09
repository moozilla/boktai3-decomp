#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
static u32 sRatatoskScriptedStateHandlers[] = {
    0x81F71D9, 0x81F721D, 0x81F7261, 0x81F72A5, 0x81F72E9, 0x81F7391, 0x81F73E1, 0x81F7431,
    0x81F7481, 0x81F74D1, 0x81F7515, 0x81F756D, 0x81F75D9, 0x81F7629, 0x81F7681, 0x81F76D9,
    0x81F7729, 0x81F77A5, 0x81F7811, 0x81F7861, 0x81F78B1, 0x81F78F5, 0x81F7939};
void Callback_InvokeActor(void *, u32);
void Ratatosk_UpdateScriptedState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskScriptedStateHandlers[p->actionPhase]);
}

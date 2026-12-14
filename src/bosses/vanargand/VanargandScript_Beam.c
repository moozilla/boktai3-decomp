#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_Beam(struct VanargandPairAttack *panel)
{
    if (Vanargand_ConsumeActionEntry(panel))
        Vanargand_RequestState(panel, VANARGAND_STATE_CHARGE_BEAM);
    if (panel->actionTimer > 199)
        Trigger_ConsumePending(&panel->receiver, 1);
    panel->actionTimer++;
}

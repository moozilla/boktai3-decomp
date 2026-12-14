#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_Beam(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_CHARGE_BEAM);
    if (boss->base.actionTimer > 199)
        Trigger_ConsumePending(&boss->base.messages, 1);
    boss->base.actionTimer++;
}

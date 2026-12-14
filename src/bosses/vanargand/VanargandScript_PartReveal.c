#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PartReveal(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_PART_REVEAL);
    if (boss->base.actionFinished)
        Trigger_ConsumePending(&boss->base.messages, 1);
    boss->base.actionTimer++;
}

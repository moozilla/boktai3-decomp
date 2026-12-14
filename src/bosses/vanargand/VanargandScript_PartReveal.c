#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PartReveal(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_PART_REVEAL);
    if (boss->finished)
        Trigger_ConsumePending(&boss->receiver, 1);
    boss->actionTimer++;
}

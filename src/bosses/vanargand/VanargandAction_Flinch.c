#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Flinch(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_FLINCH);
    boss->base.actionTimer++;
}

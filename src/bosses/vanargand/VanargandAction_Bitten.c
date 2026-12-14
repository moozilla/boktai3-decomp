#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Bitten(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestMove(boss, VANARGAND_MOVE_BITTEN);
    boss->base.actionTimer++;
}

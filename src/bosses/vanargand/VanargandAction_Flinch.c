#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Flinch(struct VanargandPairAttack *panel)
{
    if (Vanargand_ConsumeActionEntry(panel))
        Vanargand_RequestState(panel, VANARGAND_STATE_FLINCH);
    panel->actionTimer++;
}

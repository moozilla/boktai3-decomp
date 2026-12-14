#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_ReturnThenVolley(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss))
        Vanargand_RequestState(boss, VANARGAND_STATE_RETURN_MID);
    if (boss->finished)
        Vanargand_EnterActionPhase(boss, VANARGAND_FIGHT_VOLLEY);
    boss->actionTimer++;
}

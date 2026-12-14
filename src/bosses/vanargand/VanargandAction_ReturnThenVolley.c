#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_ReturnThenVolley(struct VanargandPairAttack *panel)
{
    if (Vanargand_ConsumeActionEntry(panel))
        Vanargand_RequestState(panel, VANARGAND_STATE_RETURN_MID);
    if (panel->finished)
        Vanargand_EnterActionPhase(panel, VANARGAND_FIGHT_VOLLEY);
    panel->actionTimer++;
}

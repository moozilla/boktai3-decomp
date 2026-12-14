#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Recover(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_RECOVER);
    if (p->base.actionFinished)
        Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_REGROW_HALVES);
    p->base.actionTimer++;
}

#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_PartLeap(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_HIT_LEAP);
    if (p->base.actionFinished)
        Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_DESCEND);
    else
        p->base.actionTimer++;
}

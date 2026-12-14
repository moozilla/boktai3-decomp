#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_PartLeap(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestMove(p, VANARGAND_MOVE_HIT_LEAP);
    if (p->base.actionFinished)
        Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_DESCEND);
    else
        p->base.actionTimer++;
}

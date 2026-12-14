#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Release(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_RELEASE_PLAYER);
    if (p->base.actionFinished)
        Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_REPOSITION);
}

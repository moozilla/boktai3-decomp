#include "bosses/vanargand/vanargand_pair_attack.h"

void Player_AddExperience(s32);

void VanargandAction_Defeat(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (p->base.actionState != 21)
            Vanargand_RequestState(p, VANARGAND_STATE_DEFEAT);
        Player_AddExperience(q->experienceReward);
    }
    p->base.actionTimer++;
}

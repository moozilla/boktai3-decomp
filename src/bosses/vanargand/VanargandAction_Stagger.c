#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAction_Stagger(void *object)
{
    struct VanargandPairAttack *p = object;
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_HIT_LEAP);
    if (p->base.actionFinished && p->base.actionTimer > 120) {
        if (!((struct VanargandPairAttack *)object)->variant) {
            Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_REPOSITION);
            Vanargand_RequestState(p, VANARGAND_STATE_IDLE);
        } else {
            Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_DASH);
            Vanargand_RequestState(p, VANARGAND_STATE_DASH);
        }
    } else {
        p->base.actionTimer++;
    }
}

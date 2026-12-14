#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Grab(void *object)
{
    struct VanargandPairAttack *p = object;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (!((struct VanargandPairAttack *)object)->variant) {
            Vanargand_RequestState(p, VANARGAND_STATE_SIDE_STRIKE);
            return;
        } else {
            Vanargand_RequestState(p, VANARGAND_STATE_GRAB_AND_CARRY);
        }
    } else if (p->base.actionFinished) {
        if (VanargandPairAttack_TestFlags(p, VANARGAND_FLAG_MOVE_ARRIVED)) {
            Vanargand_EnterActionPhase(p, VANARGAND_FIGHT_DRAIN);
        } else {
            VanargandAttack_UpdateRow(object);
            VanargandAttack_Start(object);
        }
    }
    p->base.actionTimer++;
}

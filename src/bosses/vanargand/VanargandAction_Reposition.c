#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

/* VanargandAction_LongHold, with the action animation chosen by the body's mode. */
void VanargandAction_Reposition(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (q->lowered == 0)
            Vanargand_RequestMove(p, VANARGAND_MOVE_RISE);
        else
            Vanargand_RequestMove(p, VANARGAND_MOVE_DESCEND);
    }
    if (p->base.actionFinished) {
        VanargandAttack_UpdateRow(q);
        VanargandAttack_Start(q);
    }
}

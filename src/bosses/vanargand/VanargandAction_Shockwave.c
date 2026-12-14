#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Shockwave(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (q->lowered == 0)
            Vanargand_RequestMove(p, VANARGAND_MOVE_RISE);
        else
            Vanargand_RequestMove(p, VANARGAND_MOVE_DESCEND);
    }
    if (p->base.actionFinished) {
        if (p->base.actionState == 12) {
            VanargandAttack_UpdateRow(q);
            VanargandAttack_Start(q);
        } else {
            Vanargand_RequestMove(p, VANARGAND_MOVE_SHOCKWAVE);
        }
    }
    p->base.actionTimer++;
}

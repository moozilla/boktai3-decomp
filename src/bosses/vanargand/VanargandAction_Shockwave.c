#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Shockwave(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (q->lowered == 0)
            Vanargand_RequestState(p, VANARGAND_STATE_RISE);
        else
            Vanargand_RequestState(p, VANARGAND_STATE_DESCEND);
    }
    if (p->base.actionFinished) {
        if (p->base.actionState == 12) {
            VanargandAttack_UpdateRow(q);
            VanargandAttack_Start(q);
        } else {
            Vanargand_RequestState(p, VANARGAND_STATE_SHOCKWAVE);
        }
    }
    p->base.actionTimer++;
}

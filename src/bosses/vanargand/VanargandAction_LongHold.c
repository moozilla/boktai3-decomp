#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_LongHold(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_LONG_HOLD);
    if (p->base.actionFinished) {
        VanargandAttack_UpdateRow(q);
        VanargandAttack_Start(q);
    }
}

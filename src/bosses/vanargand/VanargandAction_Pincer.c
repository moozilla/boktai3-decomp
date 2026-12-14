#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Pincer(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p) == 1)
        Vanargand_RequestState(p, VANARGAND_STATE_PINCER);
    if (p->base.actionFinished) {
        VanargandAttack_UpdateRow(q);
        VanargandAttack_Start(q);
    }
    p->base.actionTimer++;
}

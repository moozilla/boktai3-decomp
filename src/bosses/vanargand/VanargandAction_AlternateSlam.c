#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_AlternateSlam(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p) == 1)
        Vanargand_RequestMove(p, VANARGAND_MOVE_ALTERNATE_SLAM);
    if (p->base.actionFinished) {
        VanargandAttack_UpdateRow(q);
        VanargandAttack_Start(q);
    }
    p->base.actionTimer++;
}

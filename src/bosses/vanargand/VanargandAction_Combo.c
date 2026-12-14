// Tentative Vanargand ownership; field roles follow the mode transition accesses.
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_Combo(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (p->lowered == 1)
            Vanargand_RequestMove(q, VANARGAND_MOVE_RISE);
        else
            Vanargand_RequestMove(q, VANARGAND_MOVE_DOUBLE_IMPACT);
        q->base.actionTimer = 0;
    }
    if (q->base.actionFinished) {
        if (q->base.actionTimer == 0 && q->base.actionState == 16) {
            Vanargand_RequestMove(q, VANARGAND_MOVE_DOUBLE_IMPACT);
        } else if (q->base.actionState == 7) {
            Vanargand_RequestMove(q, VANARGAND_MOVE_STRIKE_FLURRY);
        } else if (q->base.actionState == 8) {
            Vanargand_RequestMove(q, VANARGAND_MOVE_RISE);
        } else {
            VanargandAttack_UpdateRow(p);
            VanargandAttack_Start(p);
        }
        q->base.actionTimer++;
    }
}

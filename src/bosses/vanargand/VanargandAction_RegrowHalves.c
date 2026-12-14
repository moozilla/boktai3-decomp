#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandAttack_UpdateRow(void *);
void VanargandAttack_Start(void *);

void VanargandAction_RegrowHalves(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestMove(p, VANARGAND_MOVE_RISE);
    if (p->base.actionFinished) {
        if (ScenePair_CountPositiveCounters(q->pair) <= 1) {
            Vanargand_RequestMove(p, VANARGAND_MOVE_REGROW_HALF);
        } else {
            VanargandAttack_UpdateRow(q);
            VanargandAttack_Start(q);
        }
    }
    p->base.actionTimer++;
}

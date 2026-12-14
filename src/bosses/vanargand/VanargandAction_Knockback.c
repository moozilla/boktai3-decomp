#include "bosses/vanargand/vanargand_pair_attack.h"

// confidence=low: enters state 25 and requests mode 13 when active.
void VanargandAction_Knockback(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p))
        Vanargand_RequestState(p, VANARGAND_STATE_KNOCKBACK);
    if (p->base.actionFinished) {
        q->proximityTimer = 0;
        Vanargand_StartAction(p, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_REPOSITION);
    } else {
        p->base.actionTimer++;
    }
}

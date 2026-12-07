#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandPair_UpdatePairConditions(void *);
void VanargandPair_ApplyPairTransition(void *);

/* ActorSoundPhase_UpdateStop, with the action animation chosen by the body's mode. */
void ActorSoundPhase_UpdateConditionalStop(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    if (Vanargand_ConsumeActionEntry(p)) {
        if (q->mode == 0)
            Vanargand_EnterAction(p, 16);
        else
            Vanargand_EnterAction(p, 13);
    }
    if (p->finished) {
        VanargandPair_UpdatePairConditions(q);
        VanargandPair_ApplyPairTransition(q);
    }
}

#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_Regrow(struct VanargandPairAttack *boss)
{
    struct VanargandPairAttack *owner = boss;
    if (Vanargand_ConsumeActionEntry(boss) == 1)
        Vanargand_RequestState(boss, VANARGAND_STATE_REGROW_HALF);
    if (boss->base.actionFinished) {
        if (ScenePair_CountPositiveCounters(owner->pair) <= 1)
            Vanargand_EnterActionPhase(boss, VANARGAND_SCRIPT_REGROW);
        else
            Trigger_ConsumePending(&boss->base.messages, 1);
    }
}

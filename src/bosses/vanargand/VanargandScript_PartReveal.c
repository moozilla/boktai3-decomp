#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PartReveal(struct VanargandPairAttack *panel)
{
    if (Vanargand_ConsumeActionEntry(panel))
        Vanargand_RequestState(panel, VANARGAND_STATE_PART_REVEAL);
    if (panel->finished)
        Trigger_ConsumePending(&panel->receiver, 1);
    panel->actionTimer++;
}

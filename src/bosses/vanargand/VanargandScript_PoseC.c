#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PoseC(struct VanargandPairAttack *boss)
{
    if (Vanargand_ConsumeActionEntry(boss)) {
        Vanargand_RequestState(boss, VANARGAND_STATE_SCRIPT_POSE_C);
        Trigger_ConsumePending(&boss->base.messages, 1);
    }
}

#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PoseB(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p) == 1)
        Vanargand_RequestState(p, VANARGAND_STATE_SCRIPT_POSE_B);
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages, 1);
}

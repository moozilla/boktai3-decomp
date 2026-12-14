#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PoseA(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p) == 1)
        Vanargand_RequestMove(p, VANARGAND_MOVE_SCRIPT_POSE_A);
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages, 1);
}

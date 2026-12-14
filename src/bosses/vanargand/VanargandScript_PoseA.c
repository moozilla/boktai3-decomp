#include "bosses/vanargand/vanargand_pair_attack.h"

u32 Trigger_ConsumePending(void *, u32);

void VanargandScript_PoseA(struct VanargandPairAttack *p)
{
    if (Vanargand_ConsumeActionEntry(p) == 1)
        Vanargand_RequestState(p, VANARGAND_STATE_SCRIPT_POSE_A);
    if (p->finished)
        Trigger_ConsumePending(&p->receiver, 1);
}

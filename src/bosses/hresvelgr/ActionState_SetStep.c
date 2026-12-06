#include "bosses/hresvelgr/boss_action_state.h"
// sets step and clears stepFrame

void ActionState_SetStep(struct BossActionState *p, u8 step)
{
    p->step = step;
    p->stepFrame = 0;
}

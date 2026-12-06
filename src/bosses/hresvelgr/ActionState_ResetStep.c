#include "bosses/hresvelgr/boss_action_state.h"
// clears step and stepFrame

void ActionState_ResetStep(struct BossActionState *p)
{
    p->step = 0;
    p->stepFrame = 0;
}

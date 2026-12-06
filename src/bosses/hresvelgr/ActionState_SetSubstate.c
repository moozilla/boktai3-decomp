#include "bosses/hresvelgr/boss_action_state.h"
// sets the substate and clears step and both frame counters; ActionState_* helper family

void ActionState_SetSubstate(struct BossActionState *p, u8 substate)
{
    p->substate = substate;
    p->step = 0;
    p->stepFrame = 0;
    p->substateFrame = 0;
}

#include "bosses/state_actor_action_entry.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_CommandHoldStill(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, HRESVELGR_MOVE_HOLD_STILL);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

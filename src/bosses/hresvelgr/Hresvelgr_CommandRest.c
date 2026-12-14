#include "bosses/state_actor_action_entry.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_CommandRest(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, HRESVELGR_MOVE_REST);
        Trigger_ConsumePending(p->receiver2, 1);
    }
}

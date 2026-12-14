#include "bosses/state_actor_action_entry.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_CommandRisingProjectile(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, HRESVELGR_MOVE_RISING_PROJECTILE);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
}

#include "bosses/state_actor_action_entry.h"
// state handler: on entry switches to animation 13 unless already in action state 13 then counts the action timer; sits among SabataState_* handlers

// confidence=low: SceneActorState_UpdateAction22 for animation 13, unless the actor is
// already in state 13.
void SabataState_HoldAnimation13(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p) && p->actionState != 13) {
        SceneActorState_SetAnimation(p, 13);
    }
    p->actionTimer++;
}

#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata.h"

void SabataReaction_Knockback(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, SABATA_MOVE_KNOCKBACK);
    } else {
        if (!SceneActorState_TestFlags(p, 1)) {
            SceneActorState_StartAction(p, SABATA_MODE_AI, 0, SABATA_STEP_WAIT);
            SceneActorState_SetAnimation(p, SABATA_MOVE_STAND);
        }
    }
    p->actionTimer++;
}

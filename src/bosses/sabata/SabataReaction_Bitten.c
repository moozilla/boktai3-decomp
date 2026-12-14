#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata.h"

void SabataReaction_Bitten(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, SABATA_MOVE_BITTEN);
    p->actionTimer++;
}

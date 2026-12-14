#include "bosses/state_actor_action_entry.h"
#include "bosses/sabata/sabata.h"

/* SABATA_REACTION_DEFEAT: ask for the defeat move once (Sabata_CheckDefeat may have started it
 * already), then count the frames. */
void SabataReaction_Defeat(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p) && p->actionState != SABATA_MOVE_DEFEAT) {
        SceneActorState_SetAnimation(p, SABATA_MOVE_DEFEAT);
    }
    p->actionTimer++;
}

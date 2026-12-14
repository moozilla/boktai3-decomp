#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void SceneActors_UpdateTransitionToState14(struct Sabata *actor)
{
    if (Sabata_TakeStepEntry(actor)) {
        u32 state = 0xe;
        actor->base.actionAnimation = state;
    }
    if (actor->base.actionFinished)
        Trigger_ConsumePending(&actor->base.messages.queue, 1);
    actor->base.actionTimer++;
}

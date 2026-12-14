#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "scene/actor/scene_event_dispatch.h"

/* Scene commands addressed to Sabata this frame (the same receiver loop as the Count's and the
 * pile driver's): 1 resumes the fight, 5 turns him to facing (value + 5) * 32, 27 and 28 start
 * and end the charge. */
void Sabata_DispatchCommands(struct Sabata *sabata)
{
    s32 i;
    struct SceneEventReceiver *receiver;
    receiver = &sabata->base.messages.queue;
    i = 0;
    if (i < sabata->base.messages.queue.count[gSceneEventDispatchState->phase]) {
        do {
            const struct SceneEventDispatchState *dispatch = gSceneEventDispatchState;
            struct SceneEventCommand *command = receiver->pending[dispatch->phase][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->kind) {
                case 1:
                    Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_WAIT);
                    break;
                case 5:
                    sabata->base.savedFacing = (command->value + 5) << 5;
                    Sabata_StartStep(sabata, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_TURN);
                    break;
                case 27:
                    Sabata_StartStep(sabata, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_CHARGE);
                    break;
                case 28:
                    Sabata_StartStep(sabata, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_END_CHARGE);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
    }
}

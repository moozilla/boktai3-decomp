#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "objects/pile_driver/pile_driver_commands.h"
// cutscene command receiver for Sabata (opcodes 1 5 27 28 set action/choice); same pattern as PileDriver_DispatchCommands and Otenko_DispatchCommands
void Sabata_DispatchCommands(struct Sabata *p)
{
    s32 i;
    struct PileDriverReceiver *receiver;
    receiver = &p->base.messages.queue;
    i = 0;
    if (i < p->base.messages.queue.count[gSceneEventDispatchState->phase]) {
        do {
            const struct SceneEventDispatchState *dispatch = gSceneEventDispatchState;
            struct PileDriverCommand *command = receiver->commands[dispatch->phase][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->opcode) {
                case 1:
                    Sabata_StartStep(p, SABATA_MODE_AI, 0, SABATA_STEP_WAIT);
                    break;
                case 5:
                    p->base.savedFacing = (command->mode + 5) << 5;
                    Sabata_StartStep(p, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_TURN);
                    break;
                case 27:
                    Sabata_StartStep(p, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_CHARGE);
                    break;
                case 28:
                    Sabata_StartStep(p, SABATA_MODE_SCRIPT, 0, SABATA_SCRIPT_END_CHARGE);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
    }
}

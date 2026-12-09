#include "bosses/sabata/sabata_attack_state.h"
#include "objects/pile_driver/pile_driver_commands.h"
// cutscene command receiver for Sabata (opcodes 1 5 27 28 set action/choice); same pattern as PileDriver_DispatchCommands and Otenko_DispatchCommands
void Sabata_DispatchCommands(struct SabataAttackActor *p)
{
    s32 i;
    struct PileDriverReceiver *receiver;
    receiver = &p->receiver;
    i = 0;
    if (i < p->receiver.count[gSceneEventDispatchState->bank]) {
        do {
            struct PileDriverCommandGlobals *globals = gSceneEventDispatchState;
            struct PileDriverCommand *command = receiver->commands[globals->bank][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->opcode) {
                case 1:
                    Sabata_QueueAction(p, 0, 0, 0);
                    break;
                case 5:
                    p->alternateDirection = (command->mode + 5) << 5;
                    Sabata_QueueAction(p, 2, 0, 1);
                    break;
                case 27:
                    Sabata_QueueAction(p, 2, 0, 2);
                    break;
                case 28:
                    Sabata_QueueAction(p, 2, 0, 3);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->bank]);
    }
}

#include "global.h"
#include "scene/actor/scene_event_dispatch.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void SceneActors_ConfigureEffect(void *, s32, s32, s32);
u32 Trigger_ConsumePending(void *, u32);
void VanargandPair_DispatchTransitionCommands(struct VanargandPairAttack *boss)
{
    struct SceneEventReceiver *receiver = &boss->base.messages.queue;
    s32 i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase]) {
        do {
            struct SceneEventDispatchState *globals = gSceneEventDispatchState;
            struct SceneEventCommand *command = receiver->pending[globals->phase][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->kind) {
                case 51:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_POSE_B);
                    break;
                case 52:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_REGROW);
                    break;
                case 62:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_ROAR);
                    break;
                case 54:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_BEAM);
                    break;
                case 53:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_IDLE);
                    break;
                case 55:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_PART_REVEAL);
                    break;
                case 56:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_RISE);
                    break;
                case 57:
                    Vanargand_StartAction(boss, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_DESCEND);
                    break;
                case 9:
                    SceneActors_ConfigureEffect(boss, command->value, 0xB4, 0xB4);
                    Trigger_ConsumePending(&boss->base.messages, 1);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
    }
}

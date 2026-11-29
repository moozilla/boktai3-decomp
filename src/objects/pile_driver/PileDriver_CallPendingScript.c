#include "objects/pile_driver/pile_driver_effects.h"
#include "script/script_call_arguments_layout.h"
void PileDriver_CallPendingScript(struct PileDriver *input, u32 value)
{
    struct PileDriverEffectsView *panel = input;
    if (panel->pendingScriptId) {
        s32 argument;
        struct ScriptCallArguments arguments;
        arguments.count = 1;
        argument = value;
        arguments.values = &argument;
        Script_Call(panel->pendingScriptId, &arguments);
    }
}

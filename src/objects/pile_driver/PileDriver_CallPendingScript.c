#include "objects/pile_driver/pile_driver_effects.h"
#include "script/script_call_arguments_layout.h"
void PileDriver_CallPendingScript(struct PileDriver *input, u32 value)
{
    struct PileDriverEffectsView *panel = (void *)input;
    u32 scriptId = panel->pendingScriptId;
    if (scriptId) {
        s32 argument;
        struct ScriptCallArguments arguments;
        arguments.count = 1;
        argument = value;
        arguments.values = (u32 *)&argument;
        Script_Call(scriptId, &arguments);
    }
}

#include "objects/pile_driver/pile_driver_effects.h"
#include "script/script_call_arguments_layout.h"
void PileDriver_CallPendingScript(struct PileDriver *panel, u32 value)
{
    if (panel->property) {
        s32 argument;
        struct ScriptCallArguments arguments;
        arguments.count = 1;
        argument = value;
        arguments.values = &argument;
        Script_Call(panel->property, &arguments);
    }
}

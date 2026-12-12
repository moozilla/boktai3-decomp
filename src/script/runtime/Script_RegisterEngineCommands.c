#include "script/script_virtual_machine.h"

extern const struct ScriptCommandEntry gScriptEngineCommands[8];

void Script_InitEngineCommandHook(void);

u32 Script_RegisterEngineCommands(void)
{
    Script_InitEngineCommandHook();
    Script_ClearCommandTables();
    gCommandSet.next = 0;
    gCommandSet.count = sizeof(gScriptEngineCommands) / sizeof(gScriptEngineCommands[0]);
    gCommandSet.entries = gScriptEngineCommands;
    return Script_RegisterCommandTable(&gCommandSet);
}

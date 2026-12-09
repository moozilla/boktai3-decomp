#include "global.h"
#include "engine/ram.h"
struct CommandSet {
    void *next;
    u32 count;
    const void *entries;
};
extern const u8 gScriptEngineCommands[];
void Script_InitEngineCommandHook(void);
void Script_ClearCommandTables(void);
u32 Script_RegisterCommandTable(struct CommandSet *);
u32 Script_RegisterEngineCommands(void)
{
    Script_InitEngineCommandHook();
    Script_ClearCommandTables();
    gCommandSet.next = 0;
    gCommandSet.count = 8;
    gCommandSet.entries = gScriptEngineCommands;
    return Script_RegisterCommandTable(&gCommandSet);
}

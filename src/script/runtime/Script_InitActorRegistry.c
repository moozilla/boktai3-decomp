#include "script/actor_registry.h"
extern const u32 gScriptActorRegistry[];

void Script_InitActorRegistry(void)
{
    const u32 *entry;
    gScriptActorRegistryCount = 0;
    for (entry = gScriptActorRegistry; entry[1] != 0; entry += 2)
        gScriptActorRegistryCount++;
}

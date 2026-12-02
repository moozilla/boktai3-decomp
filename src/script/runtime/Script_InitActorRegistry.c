#include "script/actor_registry.h"
extern const u32 gUnk_08603300[];

void Script_InitActorRegistry(void)
{
    const u32 *entry;
    gScriptActorRegistryCount = 0;
    for (entry = gUnk_08603300; entry[1] != 0; entry += 2)
        gScriptActorRegistryCount++;
}

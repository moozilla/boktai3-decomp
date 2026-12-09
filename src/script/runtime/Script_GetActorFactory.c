#include "script/actor_registry.h"
extern const u32 gScriptActorRegistry[];

u32 Script_SearchActorRegistry(u32, u32, u32, u32);

u32 Script_GetActorFactory(u32 a)
{
    return Script_SearchActorRegistry(a, (u32)gScriptActorRegistry, 0, gScriptActorRegistryCount);
}

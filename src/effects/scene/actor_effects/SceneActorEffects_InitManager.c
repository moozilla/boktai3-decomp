#include "global.h"
#include "engine/ram.h"
#include "effects/scene/active_list_layout.h"
u32 AnimData_FindEntry(u32);
u32 ScriptProc_Start(u32, u32);
u32 SceneActorEffects_InitManager(struct ActiveList *manager)
{
    gSceneActorEffectsManager = manager;
    manager->head = 0;
    manager->animData = (void *)AnimData_FindEntry(0x1c1a);
    manager->sequence = (void *)ScriptProc_Start(0x922e, 0xd1b8);
    return 0;
}

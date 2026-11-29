#include "global.h"
#include "engine/ram.h"
#include "objects/wooden_crate/wooden_crate.h"

u32 ScriptProc_Start(u32, u32);

u32 WoodenCrate_InitManager(struct WoodenCrateManager *manager)
{
    manager->animationData = (void *)ScriptProc_Start(0x922E, 0xB952);
    gWoodenCrateManager = (void *)manager;
    manager->used = 0;
    return 0;
}

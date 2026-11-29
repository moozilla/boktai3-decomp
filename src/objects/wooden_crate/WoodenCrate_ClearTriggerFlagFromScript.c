#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

s32 Script_GetKeywordValue(s32, s32);
struct WoodenCrate *WoodenCrate_FindByName(u32);
void WoodenCrate_ClearFlags(struct WoodenCrate *, u16);

void WoodenCrate_ClearTriggerFlagFromScript(void)
{
    u32 name = Script_GetKeywordValue('n', 0);
    if (name != 0) {
        struct WoodenCrate *crate = WoodenCrate_FindByName(name);
        if (crate != 0)
            WoodenCrate_ClearFlags(crate, 0x10);
    }
}

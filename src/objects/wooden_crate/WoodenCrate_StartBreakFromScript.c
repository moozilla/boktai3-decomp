#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

s32 Script_GetKeywordValue(s32, s32);
struct WoodenCrate *WoodenCrate_FindByName(u32);
void WoodenCrate_SetFlags(struct WoodenCrate *, u16);
void WoodenCrate_ClearFlags(struct WoodenCrate *, u16);

void WoodenCrate_StartBreakFromScript(void)
{
    u32 name = Script_GetKeywordValue('n', 0);
    if (name != 0) {
        struct WoodenCrate *crate = WoodenCrate_FindByName(name);
        if (crate != 0) {
            WoodenCrate_SetFlags(crate, 0x18);
            WoodenCrate_ClearFlags(crate, 4);
        }
    }
}

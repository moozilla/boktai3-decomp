#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

s32 Script_GetKeywordValue(s32, s32);
struct WoodenCrate *WoodenCrate_FindByName(u32);

s32 WoodenCrate_GetFlagsFromScript(void)
{
    u32 name = Script_GetKeywordValue('n', 0);
    if (name != 0) {
        struct WoodenCrate *crate = WoodenCrate_FindByName(name);
        if (crate != 0)
            return crate->crateFlags;
    }
    return -1;
}

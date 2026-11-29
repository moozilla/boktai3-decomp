#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

u8 WoodenCrate_HasFlags(struct WoodenCrate *crate, u32 flags)
{
    if (crate->crateFlags & flags)
        return TRUE;
    return FALSE;
}

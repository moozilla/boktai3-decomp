#include "global.h"
#include "system/save/resource_lookup.h"
extern const struct ResourceLookupEntry gUnk_08E87B78[];

u32 ResourceLookup_FindValue(u32, const struct ResourceLookupEntry *, s32, s32);

u32 PaletteSet_GetSlotForId(u16 a)
{
    return ResourceLookup_FindValue(a, gUnk_08E87B78, 0, 0xb6);
}

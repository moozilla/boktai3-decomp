#include "global.h"
#include "system/save/resource_lookup.h"
extern const struct ResourceLookupEntry gPaletteSetSlotLookup[];

u32 ResourceLookup_FindValue(u32, const struct ResourceLookupEntry *, s32, s32);

u32 PaletteSet_GetSlotForId(u16 a)
{
    return ResourceLookup_FindValue(a, gPaletteSetSlotLookup, 0, 0xb6);
}

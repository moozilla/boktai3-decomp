#include "global.h"
#include "resource_registry.h"

extern s32 gUnk_030052F0;

struct ResourceRegistryEntry *ResourceRegistry_FindEntry(u16 id)
{
    struct ResourceRegistryEntry *s = gResourceRegistryEntries;
    s32 i = 0;
    for (; i < gUnk_030052F0; i++, s++) {
        if ((s->flags & 0x80) != 0 && s->id == id)
            return s;
    }
    return 0;
}

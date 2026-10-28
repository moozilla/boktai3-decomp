#include "global.h"
#include "resource_registry.h"
extern s32 gUnk_030052F0;
struct ResourceRegistryEntry *ResourceRegistry_AllocateEntry(void)
{
    s32 i;
    struct ResourceRegistryEntry *entry;
    do {
        for (entry = gResourceRegistryEntries, i = 0; i < gUnk_030052F0; i++, entry++) {
            do {
                if (!(entry->flags & 0x80))
                    return entry;
            } while (0);
        }
        gUnk_030052F0++;
        if (gUnk_030052F0 > 31)
            return 0;
    } while (0);
    return entry;
}

#include "engine/ewram_layout.h"
#include "engine/resource_registry.h"
#include "engine/runtime.h"

struct ResourceRegistryEntry *ResourceRegistry_AllocateEntry(void)
{
    struct ResourceRegistryEntry *entry = EWRAM_TABLES->resources;
    s32 i;

    for (i = 0; i < gResourceRegistryCount; i++, entry++) {
        if (!(entry->flags & 0x80))
            return entry;
    }

    gResourceRegistryCount++;
    if (gResourceRegistryCount >= 32)
        return 0;
    return entry;
}

struct ResourceRegistryEntry *ResourceRegistry_FindEntry(u16 id)
{
    struct ResourceRegistryEntry *entry = EWRAM_TABLES->resources;
    s32 i;

    for (i = 0; i < gResourceRegistryCount; i++, entry++) {
        if ((entry->flags & 0x80) && entry->id == id)
            return entry;
    }
    return 0;
}

void ResourceRegistry_Initialize(void)
{
    gResourceRegistryCount = 0;
}

void Heap_Free(void *);

void ResourceRegistry_ClearEntries(u32 keep)
{
    s32 last = 0;
    struct ResourceRegistryEntry *entry = EWRAM_TABLES->resources;
    s32 i;

    for (i = 0; i < gResourceRegistryCount; i++, entry++) {
        if (entry->flags & 0x80) {
            if ((entry->flags & 1) && !(keep & 1)) {
                last = i;
            } else {
                if (entry->flags & 2)
                    Heap_Free(entry->data);
                entry->id = 0;
                entry->flags = 0;
            }
        }
    }
    gResourceRegistryCount = last + 1;
}

struct ResourceRegistryEntry *ResourceRegistry_AllocateEntry(void);

void ResourceRegistry_RegisterResource(u16 id, void *data, s32 flags)
{
    struct ResourceRegistryEntry *entry = ResourceRegistry_AllocateEntry();
    if (entry != 0) {
        entry->id = id;
        entry->data = data;
        entry->flags = flags | 0x80;
    }
}

struct ResourceRegistryEntry *ResourceRegistry_FindEntry(u16);

void ResourceRegistry_UnregisterResource(u16 id)
{
    struct ResourceRegistryEntry *s = ResourceRegistry_FindEntry(id);
    if (s != 0)
        s->flags = 0;
}

void *ResourceRegistry_GetResource(u16 id)
{
    struct ResourceRegistryEntry *s = ResourceRegistry_FindEntry(id);
    if (s == 0)
        return 0;
    return s->data;
}

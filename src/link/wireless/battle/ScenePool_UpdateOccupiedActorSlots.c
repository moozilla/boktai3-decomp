#include "global.h"
#include "link/wireless/scene_pool.h"

int ScenePool_IsEntryOutsidePlayerBounds(struct ScenePoolManager *, struct ScenePoolActor *,
                                         struct ScenePoolEntry *);
void ScenePool_ReleaseActorSlot(struct ScenePoolManager *, struct ScenePoolActor *,
                                struct ScenePoolEntry *, u32);
void ScenePool_UpdateOccupiedActor(struct ScenePoolManager *, struct ScenePoolActor *,
                                   struct ScenePoolEntry *, u32);
void ScenePool_UpdateOccupiedActorSlots(struct ScenePoolManager *manager)
{
    struct ScenePoolActor *slot;
    u32 i;
    manager->currentConfiguration = 0;
    slot = manager->actors;
    for (i = 0; i < manager->configuration; i++, slot++) {
        if (slot->entryIndex != -1) {
            struct ScenePoolEntry *entry = &manager->entries[slot->entryIndex];
            if (ScenePool_IsEntryOutsidePlayerBounds(manager, slot, entry))
                ScenePool_ReleaseActorSlot(manager, slot, entry, i);
            else
                ScenePool_UpdateOccupiedActor(manager, slot, entry, i);
            manager->currentConfiguration++;
        }
    }
}
u32 ScenePool_GetRegistryBucketIndex(u32 unused, u32 value)
{
    return (value >> 16) & 15;
}

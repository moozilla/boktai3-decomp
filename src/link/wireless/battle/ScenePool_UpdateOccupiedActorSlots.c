#include "global.h"
#include "link/wireless/scene_pool.h"
int ScenePool_IsEntryOutsidePlayerBounds(struct ScenePoolManager *, struct ScenePoolActor *,
                                         struct ScenePoolEntry *);
void ScenePool_ReleaseActorSlot(struct ScenePoolManager *, struct ScenePoolActor *,
                                struct ScenePoolEntry *, u32);
void ScenePool_UpdateOccupiedActor(struct ScenePoolManager *, struct ScenePoolActor *,
                                   struct ScenePoolEntry *, u32);
void ScenePool_UpdateOccupiedActorSlots(struct ScenePoolManager *p)
{
    struct ScenePoolActor *actor;
    u32 i;
    p->currentConfiguration = 0;
    actor = p->actors;
    for (i = 0; i < p->configuration; i++, actor++) {
        if (actor->entryIndex != -1) {
            struct ScenePoolEntry *entry = &p->entries[actor->entryIndex];
            if (ScenePool_IsEntryOutsidePlayerBounds(p, actor, entry))
                ScenePool_ReleaseActorSlot(p, actor, entry, i);
            else
                ScenePool_UpdateOccupiedActor(p, actor, entry, i);
            p->currentConfiguration++;
        }
    }
}
u32 ScenePool_GetRegistryBucketIndex(u32 unused, u32 value)
{
    return (value >> 16) & 15;
}

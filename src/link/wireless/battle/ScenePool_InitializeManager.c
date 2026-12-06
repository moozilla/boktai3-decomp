#include "link/wireless/scene_pool.h"
#include "engine/ram.h"

void ScenePool_InitializeActor(struct ScenePoolManager *, struct ScenePoolActor *);
u32 ScenePool_GetRegistryBucketIndex(struct HashTable *, u32);

s32 ScenePool_InitializeManager(struct ScenePoolManager *manager)
{
    u32 capacity;
    struct ScenePoolEntry *entries;
    s32 i;
    gScenePool = (u32)manager;
    manager->configuration = Script_GetKeywordValue('a', 1);
    manager->activeCount = 0;
    capacity = Script_GetKeywordValue('m', 0x60);
    manager->capacity = capacity;
    entries = Heap_Alloc(capacity * sizeof(struct ScenePoolEntry));
    manager->entries = entries;
    if (!entries)
        return -1;
    Memory_Clear(entries, manager->capacity * sizeof(struct ScenePoolEntry));
    for (i = 0; i < 4; i++)
        ScenePool_InitializeActor(manager, &manager->actors[i]);
    HashTable_Init(&manager->registry, 16, ScenePool_GetRegistryBucketIndex);
    return 0;
}

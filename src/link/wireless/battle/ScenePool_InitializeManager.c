#include "link/wireless/scene_pool.h"
#include "engine/ram.h"

void sub_0803CEE8(struct ScenePoolManager *, struct ScenePoolActor *);
void HashTable_Init(u32 *, u32, void *);
void ScenePool_GetRegistryBucketIndex();

s32 ScenePool_InitializeManager(struct ScenePoolManager *m)
{
    s32 i;
    gScenePool = (u32)m;
    m->configuration = Script_GetKeywordValue('a', 1);
    m->activeCount = 0;
    m->capacity = Script_GetKeywordValue('m', 0x60);
    m->entries = Heap_Alloc(m->capacity * sizeof(*m->entries));
    if (!m->entries)
        return -1;
    Memory_Clear(m->entries, m->capacity * sizeof(*m->entries));
    for (i = 0; i < 4; i++)
        sub_0803CEE8(m, &m->actors[i]);
    HashTable_Init(m->registry, 0x10, ScenePool_GetRegistryBucketIndex);
    return 0;
}

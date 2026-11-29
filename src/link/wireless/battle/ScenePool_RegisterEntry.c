#include "global.h"
#include "link/wireless/scene_pool.h"
u32 ScenePool_PackResourceKey(u32, void *);
void ScenePool_RegisterEntry(struct ScenePoolManager *manager, struct ScenePoolEntry *entry)
{
    u32 key = ScenePool_PackResourceKey(entry->origin, entry);
    HashNode_Init(&entry->node, key, (u32)entry);
    HashTable_InsertNode(&manager->registry, &entry->node);
}

#include "global.h"
#include "link/wireless/scene_pool.h"
void *ScenePool_PackResourceKey(int, void *);
void HashNode_Init(void *, void *, void *);
void HashTable_InsertNode(void *, void *);
void ScenePool_RegisterEntry(struct ScenePoolManager *p, struct ScenePoolEntry *entry)
{
    void *key = ScenePool_PackResourceKey(entry->origin, entry);
    HashNode_Init(entry, key, entry);
    HashTable_InsertNode(p->registry, entry);
}

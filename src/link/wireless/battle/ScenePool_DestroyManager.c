#include "link/wireless/scene_pool.h"
#include "engine/ram.h"

void ScenePool_DestroyActorSlot(struct ScenePoolManager *, struct ScenePoolActor *);
void HashTable_Destroy(u32 *);
void Heap_Free(void *);

u32 ScenePool_DestroyManager(struct ScenePoolManager *manager)
{
    s32 i;
    for (i = 0; i < 4; i++)
        ScenePool_DestroyActorSlot(manager, &manager->actors[i]);
    HashTable_Destroy(manager->registry);
    Heap_Free(manager->entries);
    manager->entries = NULL;
    gScenePool = 0;
    return 0;
}

#include "effects/particles/scene_particle_burst.h"
#include "engine/ram.h"
#include "engine/task_manager.h"

static inline u8 IsUsed(u32 *used, u32 index)
{
    if (*used & (1 << index))
        return 1;
    return 0;
}

s32 SceneParticleBurst_Destroy(struct SceneParticleBurstPool *pool)
{
    s32 i = 0;
    u32 *used = &pool->used;
    struct SceneParticleBurstSlot *slot = pool->slots;

    for (; i < 32; slot++, i++) {
        if (IsUsed(used, i))
            Effect_Remove(&pool->effects[slot->index]);
    }
    Task_SetManager(NULL, (void **)&gSceneParticleBurstPool);
    return 0;
}

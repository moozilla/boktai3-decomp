#include "effects/particles/scene_particle_pool.h"
#include "engine/ram.h"
#include "engine/task_manager.h"

static inline u8 Occupied(const u32 *mask, u32 bit)
{
    if (*mask & bit)
        return TRUE;
    return FALSE;
}

s32 SceneParticlePool_Destroy(struct SceneParticlePool *pool)
{
    s32 i = 0;
    u32 *used = &pool->used;
    struct SceneParticleSlot *slot = pool->slots;

    for (; i < 8; slot++, i++) {
        if (Occupied(used, 1 << i))
            Effect_Remove(&pool->effects[slot->index]);
    }
    Task_SetManager(NULL, (void **)&gSceneParticleEmitterPool);
    return 0;
}

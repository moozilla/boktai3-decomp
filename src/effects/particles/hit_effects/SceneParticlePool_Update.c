#include "effects/particles/scene_particle_pool.h"
#include "engine/ram.h"
void SceneParticleBurst_NoOp(void);
void SceneParticle_UpdateSlot(struct SceneParticlePool *, struct SceneParticleSlot *);
void SceneParticle_ReleaseSlot(struct SceneParticlePool *, struct SceneParticleSlot *);
static void (*sSceneParticlePoolStateHandlers[])() = {
    SceneParticleBurst_NoOp,
    SceneParticle_UpdateSlot,
    SceneParticle_ReleaseSlot,
};
static inline u8 Occupied(const u32 *mask, u32 bit)
{
    if (*mask & bit)
        return TRUE;
    return FALSE;
}
static inline u32 *SlotMask(struct SceneParticlePool *pool)
{
    return &pool->used;
}
s32 SceneParticlePool_Update(struct SceneParticlePool *pool)
{
    s32 i;
    u32 *used;
    struct SceneParticleSlot *slot;

    if (!pool->used)
        return 0;
    for (i = 0, used = SlotMask(pool), slot = pool->slots; i < 8; slot++, i++) {
        if (Occupied(used, 1 << i))
            sSceneParticlePoolStateHandlers[slot->state](pool, slot);
    }
    return 0;
}

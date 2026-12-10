#include "effects/particles/scene_particle_burst.h"
#include "engine/video/render.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
void SceneActorControl_ReturnImmediately(void);
void SceneParticleBurst_UpdateSlot(struct SceneParticleBurstPool *,
                                   struct SceneParticleBurstSlot *);
void SceneParticleBurst_ReleaseSlot(struct SceneParticleBurstPool *,
                                    struct SceneParticleBurstSlot *);
static void *sSceneParticleBurstStateHandlers[] = {
    SceneActorControl_ReturnImmediately,
    SceneParticleBurst_UpdateSlot,
    SceneParticleBurst_ReleaseSlot,
};
static inline u8 IsUsed(u32 *used, u32 index)
{
    if (*used & (1 << index))
        return 1;
    return 0;
}
s32 SceneParticleBurst_Update(struct SceneParticleBurstPool *pool)
{
    s32 i;
    u32 pauseMask;
    struct SceneParticleBurstSlot *slot;

    if (!pool->used)
        return 0;
    i = 0;
    pauseMask = 0x200;
    slot = pool->slots;

    for (; i < 32; slot++, i++) {
        if (IsUsed(&pool->used, i)) {
            struct SceneParticleBurstSlot *current = slot;

            if ((Engine_PauseBits(pauseMask) ||
                 ((gEngineFlags & 0x800) && (gEnginePauseFlags & 7))) &&
                (slot->flags & 1))
                continue;
            sub_08249240(pool, current, sSceneParticleBurstStateHandlers[current->state]);
        }
    }
    return 0;
}

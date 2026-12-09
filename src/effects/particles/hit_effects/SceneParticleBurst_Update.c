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
static inline u8 IsUsed(struct SceneParticleBurstPool *p, u32 index)
{
    if (p->used & (1U << index))
        return 1;
    return 0;
}
s32 SceneParticleBurst_Update(struct SceneParticleBurstPool *pool)
{
    if ((*(&pool))->used) {
        s32 i = 0;
        u32 pauseMask = 0x200;
        struct SceneParticleBurstSlot *slot = pool->slots;

        for (; i < 32; slot++, i++) {
            if (IsUsed(pool, i)) {
                struct SceneParticleBurstSlot *current = slot;

                if ((Engine_PauseBits(pauseMask) ||
                     ((gEngineFlags & 0x800) && (gEnginePauseFlags & 7))) &&
                    (slot->flags & 1))
                    continue;
                sub_08249240(pool, current, sSceneParticleBurstStateHandlers[current->state]);
            }
        }
    }
    return 0;
}

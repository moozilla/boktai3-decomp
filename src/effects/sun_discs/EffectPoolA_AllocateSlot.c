#include "global.h"
#include "effects/sun_discs/sun_disc.h"
void Memory_Clear(void *, u32);
static inline u8 EffectPool_IsUsed(u32 *used, u32 mask)
{
    if (*used & mask)
        return TRUE;
    return FALSE;
}
struct SunDiscSprite *EffectPoolA_AllocateSlot(struct SunDiscPool *pool)
{
    s32 i;
    for (i = 0; i < 12; i++) {
        if (!EffectPool_IsUsed(&pool->used, 1U << i)) {
            struct SunDiscSprite *slot = &pool->sprites[i];
            Memory_Clear(slot, sizeof(*slot));
            pool->used |= 1U << i;
            slot->slot = i;
            return slot;
        }
    }
    return NULL;
}

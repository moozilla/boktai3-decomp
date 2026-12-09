#include "global.h"
#include "effects/sun_discs/sun_disc.h"
struct EffectPoolSlot {
    u8 unknown[0xF2];
    u8 state;
    u8 index;
    u8 tail[8];
};
struct EffectPool {
    u8 unknown[0x38];
    u32 used;
    struct EffectPoolSlot slots[12];
    u32 suspended;
};
void SunDiscPool_InitModule(void);
void SunDiscPool_UpdateTravellingDisc(struct SunDiscPool *, struct SunDiscSprite *);
void SunDiscPool_UpdateFallingDisc(struct SunDiscPool *, struct SunDiscSprite *);
struct SunDiscEffect;
struct SunDiscEffectPool;
void SunDiscEffect_Update(struct SunDiscEffectPool *, struct SunDiscEffect *);
void SunDiscSprite_Update(void *, struct SunDiscSprite *);
static void *sSunDiscEffectHandlers[] = {
    SunDiscPool_InitModule,        SunDiscPool_UpdateTravellingDisc,
    SunDiscPool_UpdateFallingDisc, SunDiscEffect_Update,
    SunDiscSprite_Update,
};
s32 sub_08249240(void *, void *, void *);
static inline u8 EffectPool_IsUsed(u32 *used, u32 mask)
{
    if (*used & mask)
        return TRUE;
    return FALSE;
}
s32 EffectPool_UpdateSlots(struct EffectPool *pool)
{
    s32 i;
    u8 *state;
    struct EffectPoolSlot *slot;
    if (!pool->suspended) {
        void **callbacks;
        i = 0;
        callbacks = sSunDiscEffectHandlers;
        state = &pool->slots[0].state;
        slot = pool->slots;
        do {
            if (EffectPool_IsUsed(&pool->used, 1 << i))
                sub_08249240(pool, slot, callbacks[*state]);
            state += 0xFC;
            slot++;
            i++;
        } while (i <= 11);
        return 0;
    }
    // No return value on this path: the ROM leaves the argument in r0.
}

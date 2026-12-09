#include "effects/projectiles/sprite_projectile.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"

extern u32 gPlayerSlotStatus[4];
void BurstSpark_RunIdleHook(void);
void SpriteProjectile_UpdateRebounds(void *, struct Projectile *);
void SpriteProjectile_UpdateExpiry(void *, struct Projectile *);
void PooledSprite_UpdateRemoval(void *, struct Projectile *);
static void *sStateSlotPoolHandlers[] = {
    BurstSpark_RunIdleHook,
    SpriteProjectile_UpdateRebounds,
    SpriteProjectile_UpdateExpiry,
    PooledSprite_UpdateRemoval,
};
s32 sub_08249240(void *, void *, void *);
static inline u8 Occupied(const u32 *mask, u32 bit)
{
    if (*mask & bit)
        return TRUE;
    return FALSE;
}
s32 StateSlotPool_Update(struct ProjectilePool *input)
{
    struct ProjectilePool *pool = input;
    struct Projectile *slots = pool->entries;
    s32 i;
    if (pool->allocated) {
        if (!Engine_PauseBits(0x400)) {
            u32 blockedMask = 4;
            u32 blocked = gPlayerSlotStatus[0] & blockedMask;
            if (!blocked) {
                u32 *used;
                void **table;
                i = 0;
                {
                    u16 usedOffset = (u32) & ((struct ProjectilePool *)0)->allocated;
                    used = (void *)((u32)slots + usedOffset - 0x18);
                }
                table = sStateSlotPoolHandlers;
                do {
                    if (Occupied(used, 1 << i)) {
                        struct Projectile *slot = (void *)((u32)i * sizeof(*slots) + (u32)slots);
                        sub_08249240(pool, slot, table[slot->active]);
                    }
                    i++;
                } while (i < 10);
            }
        }
    }
    return 0;
}

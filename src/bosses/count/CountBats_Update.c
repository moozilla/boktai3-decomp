#include "scene/collision/contact_swarm.h"
#include "player/player.h"
#include "engine/video/display_sprite_playback.h"
void Palette_InterpolateBanks(void *, void *, void *, s32, s32);
void CountBats_UpdateIdle(struct ContactSwarm *, struct ContactSwarmSlot *, s32);
void CountBats_UpdateAdvance(struct ContactSwarm *, struct ContactSwarmSlot *, s32);
void CountBats_UpdateTracking(struct ContactSwarm *, struct ContactSwarmSlot *, s32);
void CountBats_UpdateCharge(struct ContactSwarm *, struct ContactSwarmSlot *, s32);
void CountBats_UpdateReaction(struct ContactSwarm *, struct ContactSwarmSlot *, s32);
static void (*sCountBatsStateHandlers[])(struct ContactSwarm *, struct ContactSwarmSlot *, s32) = {
    CountBats_UpdateIdle,   CountBats_UpdateAdvance,  CountBats_UpdateTracking,
    CountBats_UpdateCharge, CountBats_UpdateReaction,
};
u32 CountBats_Update(struct ContactSwarm *pool)
{
    struct ContactSwarmSlot *slot;
    s32 index;
    if (pool->activeMask) {
        if (gPlayers[0])
            pool->target = *(const struct ContactPosition *)&gPlayers[0]->position;
        if (pool->fadeActive) {
            void *first = gPaletteBankData + 0x5A60;
            void *second = gPaletteBankData + 0x5AE0;
            Palette_InterpolateBanks(pool->palette, first, second, pool->fadeLevel, 5);
            if (!pool->fadeReverse) {
                if (++pool->fadeLevel > 30) {
                    pool->fadeLevel = 31;
                    pool->fadeReverse = 1;
                }
            } else {
                if (--pool->fadeLevel <= 0) {
                    pool->fadeLevel = 0;
                    pool->fadeReverse = 0;
                    pool->fadeActive = 0;
                }
            }
        }
        pool->resourceParity = pool->frame & 1;
        slot = pool->slots;
        for (index = 0; index < 16; index++, slot++) {
            if (pool->activeMask & (1 << index)) {
                sCountBatsStateHandlers[slot->state](pool, slot, index);
                PlayerCue_StepSequenceEnded(&slot->display.animation.draw.sprite,
                                            &slot->display.animation.sequence);
            }
        }
        pool->frame++;
    }
    return 0;
}

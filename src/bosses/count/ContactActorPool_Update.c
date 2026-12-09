#include "scene/collision/contact_actor.h"
void ContactActorPool_HideSlots(struct ContactActorPool *);
void ContactActor_UpdateDisplay(struct ContactActor *);
void Palette_InterpolateBanks(void *, void *, void *, s32, s32);
void ContactActor_UpdateAdvance(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateRoaming(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateTracking(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateRandomWalk(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateBurst(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateReaction(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateRetreat(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateAwaitHide(struct ContactActorPool *, struct ContactActor *, s32);
void ContactActor_UpdateInactive(struct ContactActorPool *, struct ContactActor *, s32);
static void (*sContactActorPoolStateHandlers[])(struct ContactActorPool *, struct ContactActor *,
                                                s32) = {
    ContactActor_UpdateAdvance,    ContactActor_UpdateRoaming,   ContactActor_UpdateTracking,
    ContactActor_UpdateRandomWalk, ContactActor_UpdateBurst,     ContactActor_UpdateReaction,
    ContactActor_UpdateRetreat,    ContactActor_UpdateAwaitHide, ContactActor_UpdateInactive,
};
u32 ContactActorPool_Update(struct ContactActorPool *pool)
{
    if (pool->state) {
        s32 fade;
        if (pool->lifetime > 599) {
            if (!pool->clearRequested) {
                pool->clearRequested = 1;
                Sound_PlaySong(0xEA);
            }
            pool->fadeMode = 2;
        }
        fade = pool->fadeMode;
        if (fade == 0) {
            if (++pool->fadeLevel > 62) {
                pool->fadeLevel = 63;
                pool->fadeMode = -1;
            }
        } else if (fade == 1) {
            if (--pool->fadeLevel <= 0) {
                pool->fadeLevel = 0;
                pool->fadeMode = -1;
            }
        } else if (fade == 2) {
            if (++pool->fadeLevel > 31) {
                pool->fadeLevel = 32;
                pool->fadeMode = -1;
            }
        }
        if (pool->fadeMode >= 0) {
            void *first = gPaletteBankData + 0x5A60;
            void *second = gPaletteBankData + 0x5AA0;
            Palette_InterpolateBanks(pool->tileData, first, second, pool->fadeLevel, 6);
        }
        if (pool->hideRequested) {
            ContactActorPool_HideSlots(pool);
        } else {
            s32 ready = 0;
            struct ContactActor *slot = pool->slots;
            s32 index;
            for (index = 0; index < 16; index++, slot++) {
                sContactActorPoolStateHandlers[slot->state](pool, slot, index);
                ContactActor_UpdateDisplay(slot);
                if (slot->state == 7)
                    ready++;
            }
            if (ready == 16 || pool->lifetime > 1199) {
                if (!pool->hideRequested)
                    pool->hideRequested = 1;
            }
            pool->lifetime++;
        }
    }
    return 0;
}

#include "effects/bursts/linked_effect.h"

extern u32 gPlayerSlotStatus[4];
void FragmentProjectilePool_InitModule(void);
void LinkedEffect_BeginRisingTravel(struct LinkedEffectPool *, struct LinkedEffect *);
void LinkedEffect_FollowTarget(struct LinkedEffectPool *, struct LinkedEffect *);
void LinkedEffect_FinishRemoval(struct LinkedEffectPool *, struct LinkedEffect *);
static void *sLinkedEffectStateHandlers[] = {
    FragmentProjectilePool_InitModule,
    LinkedEffect_BeginRisingTravel,
    LinkedEffect_FollowTarget,
    LinkedEffect_FinishRemoval,
};
s32 sub_08249240(void *, void *, void *);

static inline u32 Locked(void)
{
    u32 mask = 4;

    return gPlayerSlotStatus[0] & mask;
}

static inline u32 Paused(void)
{
    u32 mask = 0x400;

    return (gEngineFlags | gScenePauseFlags) & mask;
}

s32 ActorEffect_UpdatePool(struct LinkedEffectPool *pool)
{
    s32 i;

    if (!(Paused())) {
        if (!Locked()) {
            for (i = 0; i < 8; i++) {
                if (LinkedEffectPool_IsOccupied(pool, i))
                    sub_08249240(pool, &pool->effects[i],
                                 sLinkedEffectStateHandlers[pool->effects[i].state]);
            }
        }
    }
    return 0;
}

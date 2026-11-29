#include "global.h"
#include "objects/loot_deposits/callback_pool.h"
#include "engine/ram.h"
void Sprite_Remove(void *);
void Collider_Remove(void *);
void ScaledShadow_Destroy(void *);
s32 LootDepositCallbackPool_DestroyEntries(struct CallbackPool *pool)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (LootDepositCallbackPool_IsActive(&pool->activeMask, i)) {
            Sprite_Remove(&pool->entries[i]);
            Collider_Remove(&pool->entries[i].collider);
            if (pool->entries[i].effectIndex != -1) {
                ScaledShadow_Destroy(&pool->entries[i].shadow);
                pool->entries[i].effectIndex = -1;
            }
        }
    }
    gActorGroupPool = 0;
    return 0;
}

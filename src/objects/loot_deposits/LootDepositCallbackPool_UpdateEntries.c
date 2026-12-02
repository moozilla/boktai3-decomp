#include "global.h"
#include "objects/loot_deposits/callback_pool.h"

// foundry draft (worker best 98.4%); what differs is mostly register allocation and instruction order
#define gCallbackPoolUpdateTable gUnk_086064E8

extern void *gUnk_086064E8[];
s32 sub_08249240(void *, void *, void *);
s32 LootDepositCallbackPool_UpdateEntries(struct CallbackPool *pool)
{
    struct CallbackPoolEntry *start = pool->entries;
    s32 i;
    if (!pool->activeMask)
        return 0;
    for (i = 0; i < 4; i++) {
        if (LootDepositCallbackPool_IsActive(&pool->activeMask, i)) {
            struct CallbackPoolEntry *entry = &start[i];
            sub_08249240(pool, entry, gUnk_086064E8[entry->callbackIndex]);
        }
    }
    return 0;
}

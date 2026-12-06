#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/loot_deposits/callback_pool.h"
// Returns the active entry of the four-entry pool whose healthDisplay id matches; NULL otherwise

struct CallbackPoolEntry *LootDepositCallbackPool_FindByHealthDisplay(u32 id)
{
    struct CallbackPool *pool = gActorGroupPool;
    s32 i;
    if (!pool)
        return NULL;
    for (i = 0; i < 4; i++) {
        if (LootDepositCallbackPool_IsActive(&pool->activeMask, i)) {
            struct CallbackPoolEntry *entry = &pool->entries[i];
            if (entry->healthDisplay == id)
                return entry;
        }
    }
    return NULL;
}

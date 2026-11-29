#include "global.h"
#include "objects/items/small_callback_entry_layout.h"
#include "objects/items/small_callback_pool_layout.h"
s32 CallbackPool_InvokeActiveSmall(struct SmallCallbackPool *pool)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        if (pool->entries[i].active)
            pool->entries[i].callback(&pool->entries[i]);
    }
    return 0;
}

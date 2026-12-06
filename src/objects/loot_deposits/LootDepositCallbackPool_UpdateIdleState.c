#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/loot_deposits/callback_pool.h"
// Entry state callback: resets on entry; updates hit flash and shake; checks player range every other frame

void LootDepositCallbackPool_UpdateIdleState(void *unused, struct CallbackPoolEntry *entry)
{
    if (entry->defeated) {
        entry->frame = 0;
        entry->sprite.flags &= ~1;
        entry->defeated = 0;
    }
    LootDepositCallbackPool_UpdateHitFlash(entry);
    LootDepositCallbackPool_UpdateShake(entry);
    if (entry->frame & 1)
        LootDepositFeedback_CheckPlayerRange(entry);
    entry->frame++;
}

#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "objects/loot_deposits/callback_pool.h"
// Counts down collider response flag 4 and the hit timer; selects the hit palette bank while the timer runs

void LootDepositCallbackPool_UpdateHitFlash(struct CallbackPoolEntry *entry)
{
    struct CallbackPoolEntry *self = entry;
    if (entry->collider.responseValue) {
        entry->collider.flags |= 4;
        entry->collider.responseValue--;
    } else {
        entry->collider.flags &= ~4;
    }
    if (self->hitTimer) {
        AnimData_SelectPaletteBank((void *)entry->sprite.resource, 0x192);
        self->hitTimer--;
    } else {
        AnimData_SelectPaletteBank((void *)entry->sprite.resource, 0x1EA);
    }
}

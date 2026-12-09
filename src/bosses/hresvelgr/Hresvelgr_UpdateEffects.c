#include "global.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

struct MotionPool {
    u8 unknown0[0x5c];
    struct MotionEntry entries[32];
};
void Hresvelgr_UpdateMotionEntry(struct MotionEntry *);
void HresvelgrMotion_UpdateFalling(struct MotionEntry *);
static void (*const sHresvelgrMotionHandlers[])(struct MotionEntry *) = {
    Hresvelgr_UpdateMotionEntry,
    HresvelgrMotion_UpdateFalling,
};

void Hresvelgr_UpdateEffects(struct MotionPool *pool)
{
    s32 i;
    struct MotionEntry *entry = pool->entries;
    for (i = 0; i < 32; entry++, i++) {
        if (entry->lifetime != 0) {
            sHresvelgrMotionHandlers[entry->mode](entry);
            entry->frame++;
        }
    }
}

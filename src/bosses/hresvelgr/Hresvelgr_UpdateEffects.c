#include "global.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

struct MotionPool {
    u8 unknown0[0x5c];
    struct MotionEntry entries[32];
};
extern void (*const gHresvelgrMotionHandlers[])(struct MotionEntry *);

void Hresvelgr_UpdateEffects(struct MotionPool *pool)
{
    s32 i;
    struct MotionEntry *entry = pool->entries;
    for (i = 0; i < 32; entry++, i++) {
        if (entry->lifetime != 0) {
            gHresvelgrMotionHandlers[entry->mode](entry);
            entry->frame++;
        }
    }
}

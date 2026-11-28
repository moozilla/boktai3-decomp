#include "global.h"
#include "bosses/hresvelgr/motion_entry_layout.h"

struct MotionPool {
    u8 unknown0[0x5c];
    struct MotionEntry entries[32];
};
extern void (*const gUnk_08611F40[])(struct MotionEntry *);

void Hresvelgr_UpdateEffects(struct MotionPool *pool)
{
    s32 i;
    struct MotionEntry *entry = pool->entries;
    for (i = 0; i < 32; entry++, i++) {
        if (entry->lifetime != 0) {
            gUnk_08611F40[entry->mode](entry);
            entry->frame++;
        }
    }
}

#include "global.h"
/* Effect pool family names and field interpretations are tentative. */
struct EffectPoolEntry {
    u8 unknown0[0x158];
    u8 frame;
    u8 unknown159[5];
    u16 state;
    u8 unknown160[0x18];
};
struct EffectPool {
    u8 unknown0[0x48];
    struct EffectPoolEntry entries[3];
};
void HresvelgrEffectPool_UpdateEntry(struct EffectPool *, struct EffectPoolEntry *);
void HresvelgrEffectPool_UpdateActiveEntries(struct EffectPool *pool)
{
    s32 i;
    struct EffectPoolEntry *entry = pool->entries;
    u32 unused[2];
    ZeroFill8(unused);
    for (i = 0; i < 3; entry++, i++) {
        if (entry->state) {
            HresvelgrEffectPool_UpdateEntry(pool, entry);
            entry->frame++;
        }
    }
}

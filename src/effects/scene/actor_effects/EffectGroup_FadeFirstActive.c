#include "global.h"
#include "effects/scene/effect_group_entry_layout.h"
struct EffectGroup {
    u8 active, unknown1[2], count;
    u8 unknown4[8];
    struct EffectGroupEntry entries[4];
};
s32 EffectGroup_FadeFirstActive(struct EffectGroup *group)
{
    s32 found = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        struct EffectGroupEntry *entry = &group->entries[i];
        if (entry->state == 1) {
            entry->state = 2;
            entry->fadeTimer = 10;
            entry->frame = 0;
            found = 1;
            break;
        }
    }
    if (found)
        group->count--;
    return 0;
}

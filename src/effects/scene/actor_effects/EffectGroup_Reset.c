#include "global.h"
#include "effects/scene/effect_group_entry_layout.h"
struct EffectGroup {
    u8 active, mode, cursor, count;
    u8 unknown4[8];
    struct EffectGroupEntry entries[4];
    void (*update)(struct EffectGroup *);
};
void SceneActorEffects_OnInactiveSlot(struct EffectGroup *);
s32 EffectGroup_Reset(struct EffectGroup *group)
{
    s32 i;
    group->cursor = 0;
    group->count = 0;
    group->mode = 0;
    group->update = SceneActorEffects_OnInactiveSlot;
    for (i = 0; i < 4; i++) {
        struct EffectGroupEntry *entry = &group->entries[i];
        entry->state = 0;
        entry->frame = 0;
        entry->fadeTimer = 10;
        entry->flags |= 1;
    }
}

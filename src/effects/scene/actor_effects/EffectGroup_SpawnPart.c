#include "effects/effect_group.h"
#include "effects/scene/effect_group_entry_layout.h"
struct EffectGroup {
    u8 active, mode, cursor, count;
    u8 unknown4[8];
    struct EffectGroupEntry entries[4];
};
s32 EffectGroup_SpawnPart(struct EffectGroup *group, s32 count,
                          const struct ContactPosition *position,
                          const struct ContactPosition *velocity,
                          const struct ContactPosition *spread, s32 lifetime, s32 lifetimeMask)
{
    s32 spawned = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        struct EffectGroupEntry *entry = &group->entries[i];
        if (entry->state == 1) {
            entry->flags |= 1;
            entry->state = 0;
            entry->fadeTimer = 10;
            entry->frame = 0;
            spawned = 1;
            ImpactParticleGroup_SpawnBouncing(count, group->mode, position, velocity, spread,
                                              lifetime, lifetimeMask);
            break;
        }
    }
    if (spawned) {
        group->count--;
        group->cursor--;
    }
    return 0;
}

#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "effects/shadows/scaled_shadow.h"

/* The caller tests the value left after the last initializer. The callee
 * itself has a void return. See notes/hresvelgr-motion_2026-12-12.md. */
s32 Hresvelgr_InitHomingShotCollider(struct HresvelgrEffectEntry *, s32, s32, s32);

s32 HresvelgrEffectPool_CreateEntries(struct HresvelgrEffectManager *pool)
{
    struct HresvelgrEffectEntry *entry = pool->entries;
    s32 i, result;

    for (i = 0; i < 3; i++) {
        struct ScaledShadow *shadow;

        Sprite_Init(&entry->sprite, &pool->graphics, 0);
        Anim_SetSequence(&entry->animation, pool->sequence, 3, 0, 0);
        entry->sprite.flags |= 1;

        shadow = &entry->shadow;
        ScaledShadow_Initialize(shadow, (struct ContactPosition *)&entry->sprite.position, 64, 64,
                                64, 64, 512, 1, 3, 1, 0);
        ScaledShadow_SetGraphic(shadow, 0x1C1B, 7);
        ScaledShadow_Disable(shadow);

        result = Hresvelgr_InitHomingShotCollider(entry, pool->attack, pool->force,
                                                  pool->invincibilityFrames);
        entry->lifetime = 0;
        entry->speed = 0;
        entry++;
    }
    return result;
}

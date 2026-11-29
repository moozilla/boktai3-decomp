#include "effects/sprites/transient_sprite_effects.h"
s32 TransientSpriteEffects_Destroy(struct TransientSpriteEffects *pool)
{
    s32 index;

    for (index = 0; index < 16; index++) {
        struct TransientSpriteEffect *slot = &pool->slots[index];
        if (slot->active)
            Sprite_Remove(&slot->sprite);
    }
    gTransientSpriteEffects = NULL;
    return 0;
}

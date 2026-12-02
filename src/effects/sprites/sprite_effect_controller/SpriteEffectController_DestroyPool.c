#include "effects/sprites/sprite_effect_controller.h"

static inline u8 SpriteEffectController_IsUsed(const struct SpriteEffectControllerPool *pool, s32 index)
{
    if (pool->used & (1U << index))
        return 1;
    return 0;
}

s32 SpriteEffectController_DestroyPool(struct SpriteEffectControllerPool *pool)
{
    s32 i;
    for (i = 0; i < 24; i++) {
        if (SpriteEffectController_IsUsed(pool, i)) {
            struct SpriteEffectController *slot = &pool->slots[i];
            if (slot->flags & 8) {
                struct SpriteEffectSequenceDrawable *sprite = slot->drawable;
                if (sprite->active) {
                    Sprite_Remove(sprite);
                    Heap_Free(slot->drawable);
                }
            } else {
                struct SpriteEffectTileDrawable *tile = slot->drawable;
                if (tile->active) {
                    Effect_Remove(tile);
                    Heap_Free(slot->drawable);
                }
            }
        }
    }
    gSpriteEffectControllerPool = NULL;
    return 0;
}

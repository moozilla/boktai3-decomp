#include "effects/sprites/sprite_effect_controller.h"
#include "engine/video/sprite_drawable_api.h"
#include "engine/video/render.h"

/* Indexed by size << 2 | shape, as in OAM attributes 0 and 1. */
u16 gObjShapeSizes[] = {
    0x0808, 0x0810, 0x1008, 0, /* 8x8, 16x8, 8x16 */
    0x1010, 0x0820, 0x2008, 0, /* 16x16, 32x8, 8x32 */
    0x2020, 0x1020, 0x2010, 0, /* 32x32, 32x16, 16x32 */
    0x4040, 0x2040, 0x4020, 0, /* 64x64, 64x32, 32x64 */
};

void SpriteDrawable_SelectTileFrame(struct SpriteDrawable *sprite,
                                    const struct SpriteEffectTileResource *resource, u32 frame)
{
    sprite->width = gObjShapeSizes[resource->shape];
    sprite->height = gObjShapeSizes[resource->shape] >> 8;
    sprite->attributes = ((resource->shape & 3) << 14) | ((resource->shape & 12) << 28);
    if (resource->flags & 0x10)
        sprite->attributes |= 0x2000;
    sprite->tile = (sprite->width >> 3) * (sprite->height >> 3) * frame + resource->tileBase;
}

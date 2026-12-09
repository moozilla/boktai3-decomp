#include "effects/sprites/sprite_effect_controller.h"
#include "engine/video/sprite_drawable_api.h"
extern const u16 gObjShapeSizes[];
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

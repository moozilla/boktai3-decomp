#include "global.h"
#include "engine/engine.h"
#include "engine/video/sprite_drawable_api.h"
#include "effects/orbits/screen_orbit_effect.h"

void ScreenOrbitEffect_InitSlot(struct ScreenOrbitEffect *effect, struct ScreenOrbitSlot *slot)
{
    struct SpriteDrawable *sprite;

    slot->state = 0;
    slot->age = 0;
    slot->entered = 1;
    slot->angle = 0;
    sprite = &slot->sprite;
    ParticleSprite_Initialize(sprite, effect->resource, 0x13);
    Effect_SetOrigin(sprite, -4, -4);
    SpriteDrawable_SelectTileFrame(sprite, effect->resource, 0x33);
    slot->sprite.priority = 1;
    slot->world.x = 0;
    slot->world.y = 0;
    slot->world.z = 0;
}

#include "global.h"
#include "engine/engine.h"
#include "engine/video/sprite_drawable_api.h"
#include "objects/sun_orb/sun_orb_effect.h"

void OrbitEffect_InitTrailSprites(struct OrbitEffect *effect)
{
    s32 i;

    effect->nextTrail = 0;
    effect->trailTimer = 0;
    effect->resource = AnimData_FindEntry(0x1C1E);
    for (i = 0; i < 12; i++) {
        struct SpriteDrawable *sprite = (struct SpriteDrawable *)&effect->trails[i];

        ParticleSprite_Initialize(sprite, effect->resource, 1);
        Effect_SetOrigin(sprite, -4, -4);
        if (effect->params.kind == 2) {
            SpriteDrawable_SelectTileFrame(sprite, effect->resource, 1);
            Effect_SetPalette(sprite, 1);
        } else {
            SpriteDrawable_SelectTileFrame(sprite, effect->resource, 5);
            Effect_SetPalette(sprite, 1);
        }
        sprite->priority = 1;
        sprite->depthOffset = 20;
        effect->trails[i].active = 0;
        effect->trails[i].age = 0;
    }
}

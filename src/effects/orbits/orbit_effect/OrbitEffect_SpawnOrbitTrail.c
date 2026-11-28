#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "engine/math/monster_particle_random.h"
#include "objects/sun_orb/sun_orb_effect.h"

void SpriteDrawable_SelectTileFrame(struct OrbitTrailSprite *, void *, u32);
void Effect_SetPalette(struct OrbitTrailSprite *, u32);

void OrbitEffect_SpawnOrbitTrail(struct OrbitEffect *effect)
{
    if (!(++effect->trailTimer & 3)) {
        struct OrbitTrailSprite *trail = &effect->trails[effect->nextTrail];

        if (!effect->volley.unk_06)
            trail->flags &= ~1;
        trail->flags &= ~0x200;
        trail->target = &effect->sprite.position;
        trail->radius = (ParticleRandom_ReadDirectSample(gRandomTable) & 511) + 768;
        trail->angle = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 255;
        if (effect->params.kind == 2) {
            SpriteDrawable_SelectTileFrame(trail, effect->resource, 1);
        } else {
            SpriteDrawable_SelectTileFrame(trail, effect->resource, 5);
            Effect_SetPalette(trail, 1);
        }
        trail->position.x =
            trail->target->x +
            Math_ShiftTowardZero(gUnk_086149C4[(trail->angle + 64) & 255] * trail->radius, 12);
        trail->position.y = trail->target->y;
        trail->position.z =
            trail->target->z +
            Math_ShiftTowardZero(gUnk_086149C4[trail->angle & 255] * trail->radius, 12);
        trail->active = 1;
        trail->age = 0;
        if (++effect->nextTrail > 11)
            effect->nextTrail = 0;
    }
}

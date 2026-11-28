#include "objects/solar_bomb.h"
#include "engine/math/scene_vec_polar.h"

s32 Div(s32, s32);
void SpriteDrawable_SelectTileFrame(void *, void *, u32);

void sub_08233B78(struct SolarBomb *bomb)
{
    s32 i;
    if (++bomb->age > 29) {
        for (i = 0; i < 8; i++) {
            bomb->particles[i].flags |= 1;
            SolarBomb_SetState(bomb, sub_08233CAC);
        }
        bomb->sprite.flags &= ~1;
    } else {
        s32 n = 32 - bomb->age;
        s32 d = n + 1;
        const s16 *x = &bomb->source.x, *y = &bomb->source.y, *z = &bomb->source.z;
        const s16 *sine = gUnk_086149C4;
        struct SolarBombParticle *particle = bomb->particles;
        for (i = 0; i < 8; i++) {
            particle->angle = (particle->angle + 4) & 255;
            particle->radius = Div(particle->radius * n, d);
            particle->position.x = *x + SceneVec_TruncateComponent(
                                            particle->radius * sine[(particle->angle + 64) & 255]);
            particle->position.y = (30 - bomb->age) * 10 + *y;
            particle->position.z =
                *z + SceneVec_TruncateComponent(particle->radius * sine[particle->angle & 255]);
            if (bomb->age == 8)
                SpriteDrawable_SelectTileFrame(particle, bomb->particleResource, 6);
            particle++;
        }
    }
}

#include "objects/solar_bomb.h"
#include "engine/math/scene_vec_polar.h"
// First state: particles spiral inward and descend for 30 frames then switch to the countdown state and show the bomb sprite

s32 Div(s32, s32);
void SpriteDrawable_SelectTileFrame(void *, void *, u32);

void SolarBomb_UpdateGather(struct SolarBomb *bomb)
{
    s32 i;
    if (++bomb->age > 29) {
        for (i = 0; i < 8; i++) {
            bomb->particles[i].flags |= 1;
            SolarBomb_SetState(bomb, SolarBomb_UpdateCountdown);
        }
        bomb->sprite.flags &= ~1;
    } else {
        s32 remaining = 32 - bomb->age;
        s32 previous = remaining + 1;
        for (i = 0; i < 8; i++) {
            bomb->particles[i].angle = (bomb->particles[i].angle + 4) & 255;
            bomb->particles[i].radius = Div(bomb->particles[i].radius * remaining, previous);
            bomb->particles[i].position.x =
                bomb->source.x +
                SceneVec_TruncateComponent(bomb->particles[i].radius *
                                           gUnk_086149C4[(bomb->particles[i].angle + 64) & 255]);
            bomb->particles[i].position.y = (30 - bomb->age) * 10 + bomb->source.y;
            bomb->particles[i].position.z =
                bomb->source.z +
                SceneVec_TruncateComponent(bomb->particles[i].radius *
                                           gUnk_086149C4[bomb->particles[i].angle & 255]);
            if (bomb->age == 8)
                SpriteDrawable_SelectTileFrame(&bomb->particles[i], bomb->particleResource, 6);
        }
    }
}

#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

void Sound_PlaySong(u32);

s32 ExplosionEffect_Update(struct ExplosionEffect *effect)
{
    if (effect->delay) {
        effect->delay--;
    } else {
        effect->sprite.frame = effect->age >> 2;
        if (effect->age == 0) {
            effect->sprite.flags &= ~1;
            Sound_PlaySong(0x195);
        }
        if (effect->age <= 7)
            Collider_Refresh(&effect->collider);
        effect->age++;
        if (effect->age > 23)
            Task_Kill(&effect->task);
    }
    return 0;
}

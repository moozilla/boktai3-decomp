#include "bosses/vanargand/timed_sprite.h"
// Task update registered by VanargandHead_CreateImpactSprite: shows the sprite with sound 0x195; animates by age; sinks; kills after 24 ticks

void Sound_PlaySong(u32);

// confidence=low: ExplosionEffect_Update without the start delay or collider: fades in by age,
// plays sound 0x195 on the first frame, dies after 24 frames and sinks by the speed at 0x64.
s32 VanargandHead_UpdateImpactSprite(struct TimedSprite *effect)
{
    effect->sprite.frame = effect->age >> 2;
    if (effect->age == 0) {
        effect->sprite.flags &= ~1;
        Sound_PlaySong(0x195);
    }
    effect->age++;
    if (effect->age > 23)
        Task_Kill(effect);
    effect->sprite.position.x -= effect->sinkSpeed;
    return 0;
}

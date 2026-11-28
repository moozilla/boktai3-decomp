#include "effects/scene/repeated_effect.h"
void Sound_PlaySong(s32);

void RepeatedEffect_TickLowerTransition(struct RepeatedEffect *effect)
{
    if (!effect->stateFrame)
        Sound_PlaySong(0x19f);
    effect->stateFrame++;
    if (effect->stateFrame <= 7) {
        effect->sprite.frame = 3;
    } else if (effect->stateFrame <= 15) {
        effect->sprite.frame = 4;
    } else {
        effect->sprite.frame = 5;
        RepeatedEffect_SetState(effect, 1, RepeatedEffect_TickLowerState);
    }
}

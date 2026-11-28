#include "effects/scene/repeated_effect.h"
void Sound_PlaySong(s32);

void RepeatedEffect_TickLowerRecovery(struct RepeatedEffect *effect)
{
    if (!effect->stateFrame)
        Sound_PlaySong(0x1a0);
    effect->stateFrame++;
    if (effect->stateFrame <= 7) {
        effect->sprite.frame = 4;
    } else if (effect->stateFrame <= 15) {
        effect->sprite.frame = 3;
    } else {
        effect->sprite.frame = 2;
        Sound_PlaySong(0x1a0);
        RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickNeutral);
    }
}

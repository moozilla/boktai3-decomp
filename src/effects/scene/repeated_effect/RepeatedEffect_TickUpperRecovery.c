#include "effects/scene/repeated_effect.h"

void RepeatedEffect_TickUpperRecovery(struct RepeatedEffect *effect)
{
    effect->stateFrame++;
    if (effect->stateFrame <= 7) {
        effect->sprite.frame = 7;
    } else if (effect->stateFrame <= 15) {
        effect->sprite.frame = 6;
    } else {
        effect->sprite.frame = 2;
        RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickNeutral);
    }
}

#include "effects/scene/repeated_effect.h"

void RepeatedEffect_InitState(struct RepeatedEffect *effect)
{
    if (effect->state == 0) {
        effect->sprite.frame = 0;
        RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickNeutral);
    } else if (effect->state == 2) {
        effect->sprite.frame = 8;
        RepeatedEffect_SetState(effect, 2, RepeatedEffect_TickUpperState);
    } else if (effect->state == 1) {
        effect->sprite.frame = 5;
        RepeatedEffect_SetState(effect, 1, RepeatedEffect_TickLowerState);
    }
}

#include "system/game_state/game_state.h"
#include "effects/scene/repeated_effect.h"

void RepeatedEffect_TickLowerState(struct RepeatedEffect *effect)
{
    if (gGameState->sunLevel > 0) {
        if (++effect->balance > 299)
            RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickLowerRecovery);
    }
}

#include "effects/scene/repeated_effect.h"
void Callback_InvokeActor(struct RepeatedEffect *, void (*)(struct RepeatedEffect *));
void RepeatedEffect_TickEntry(struct RepeatedEffect *effect)
{
    if (effect->constrainCell) {
        if (effect->cell == (u32)gGameState->region) {
            if (!effect->constrained)
                effect->collider.flags &= ~4;
            Callback_InvokeActor(effect, effect->update);
        } else {
            if (effect->constrained) {
                u8 state = effect->state;
                if (state == 0) {
                    RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickNeutral);
                    effect->sprite.frame = state;
                    effect->flashing = 0;
                    effect->request = 0;
                } else if (state == 2) {
                    RepeatedEffect_SetState(effect, 2, RepeatedEffect_TickUpperState);
                    effect->sprite.frame = 8;
                    effect->transitionHold = 16;
                } else if (state == 1) {
                    RepeatedEffect_SetState(effect, 2, RepeatedEffect_TickLowerState);
                    effect->sprite.frame = 5;
                    effect->transitionHold = 16;
                }
                effect->collider.flags |= 4;
                effect->constrained = 0;
            }
        }
    } else
        Callback_InvokeActor(effect, effect->update);
    if (effect->collider.cooldown)
        effect->collider.cooldown--;
}

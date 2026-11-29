#include "effects/scene/repeated_effect.h"
#include "engine/word_flags.h"
void RepeatedEffect_HandleContact(struct RepeatedEffectCollider *contact,
                                  struct RepeatedEffectCollider *other, void *context)
{
    struct RepeatedEffect *effect = context;
    if (!other->cooldown) {
        if (!Flags_MaskedWord(4, &contact->responseFlags))
            return;
        if (Flags_MaskedWord(4, &contact->contactFlags)) {
            u8 state = effect->state;
            if (state == 0)
                RepeatedEffect_SetState(effect, 2, RepeatedEffect_TickUpperTransition);
            else if (state == 1)
                RepeatedEffect_SetState(effect, 0, RepeatedEffect_TickLowerRecovery);
            other->cooldown = 30;
        } else if (contact->contactFlags & 8) {
            if (effect->state == 0)
                RepeatedEffect_SetState(effect, 1, RepeatedEffect_TickLowerTransition);
            other->cooldown = 30;
        } else if (effect->state == 0) {
            effect->request = 1;
        }
    }
}

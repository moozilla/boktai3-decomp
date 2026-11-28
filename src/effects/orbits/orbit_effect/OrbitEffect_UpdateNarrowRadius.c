#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

void OrbitEffect_UpdateNarrowRadius(struct OrbitEffect *effect)
{
    effect->scale += effect->unk_3A8;
    if (effect->scale > 0x30000) {
        effect->scale = 0x30000;
        effect->unk_3A8 = -effect->unk_3A8;
    }
    if (effect->scale < 0x18000) {
        effect->scale = 0x18000;
        effect->unk_3A8 = -effect->unk_3A8;
    }
}

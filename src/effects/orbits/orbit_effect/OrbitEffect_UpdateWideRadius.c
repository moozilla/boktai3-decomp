#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

/* Swells and shrinks the orb between 48 and 96 in 20.12 scale. */
void OrbitEffect_UpdateWideRadius(struct OrbitEffect *effect)
{
    effect->scale += effect->unk_3A8;
    if (effect->scale > 0x60000) {
        effect->scale = 0x60000;
        effect->unk_3A8 = -effect->unk_3A8;
    }
    if (effect->scale < 0x30000) {
        effect->scale = 0x30000;
        effect->unk_3A8 = -effect->unk_3A8;
    }
}

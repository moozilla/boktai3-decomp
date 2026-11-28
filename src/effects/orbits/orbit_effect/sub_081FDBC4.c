#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

/* Shows the trail sprites again, undoing OrbitEffect_HideTrailSprites. */
void sub_081FDBC4(struct OrbitEffect *effect)
{
    s32 i;

    for (i = 0; i < 12; i++)
        effect->trails[i].flags &= ~1;
    effect->volley.unk_06 = 0;
}

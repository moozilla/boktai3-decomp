#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
// Clears the hide flag on all 12 trail sprites and resets the volley field; undoes OrbitEffect_HideTrailSprites

/* Shows the trail sprites again, undoing OrbitEffect_HideTrailSprites. */
void OrbitEffect_ShowTrailSprites(struct OrbitEffect *effect)
{
    s32 i;

    for (i = 0; i < 12; i++)
        effect->trails[i].flags &= ~1;
    effect->volley.unk_06 = 0;
}

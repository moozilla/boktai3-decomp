#include "effects/projectiles/timed_effect_manager.h"
void SpriteDrawable_SelectTileFrame(void *, void *, u32);
void Effect_SetPalette(void *, u32);

void ProjectileTask_SetTrailSpriteResources(struct TimedEffectManager *manager, u32 animation)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        SpriteDrawable_SelectTileFrame(&manager->effects[i], manager->trailResource, animation);
        Effect_SetPalette(&manager->effects[i], 1);
    }
}

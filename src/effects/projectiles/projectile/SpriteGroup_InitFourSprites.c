#include "effects/projectiles/timed_effect_manager.h"
void *AnimData_FindEntry(s32);
void ParticleSprite_Initialize(void *, void *, u32);
void Effect_SetOrigin(void *, s32, s32);
void SpriteDrawable_SelectTileFrame(void *, void *, u32);
void Effect_SetPalette(void *, u32);

void SpriteGroup_InitFourSprites(struct TimedEffectManager *manager, u32 animation)
{
    s32 i;
    manager->nextTrail = 0;
    manager->trailResource = AnimData_FindEntry(0x1C1E);
    for (i = 0; i < 4; i++) {
        struct TimedEffectTrail *trail = &manager->effects[i];
        ParticleSprite_Initialize(trail, manager->trailResource, 1);
        Effect_SetOrigin(trail, -4, -4);
        SpriteDrawable_SelectTileFrame(trail, manager->trailResource, animation);
        Effect_SetPalette(trail, 1);
        trail->active = 0;
    }
}

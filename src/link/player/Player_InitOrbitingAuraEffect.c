#include "global.h"
#include "player/player.h"

/* Tentative role: initialize a hidden effect sprite. */
void *AnimData_FindEntry(s32);
void ParticleSprite_Initialize(struct PlayerEffectSprite *, void *, s32);
void Effect_SetOrigin(struct PlayerEffectSprite *, s32, s32);
void SpriteDrawable_SelectTileFrame(struct PlayerEffectSprite *, void *, s32);
void Player_InitOrbitingAuraEffect(struct Player *p)
{
    struct PlayerEffectSprite *sprite;
    p->visualEffects7A0[0].orbitGraphics = AnimData_FindEntry(0x1c1c);
    sprite = &p->visualEffects7D0[0].sprite;
    ParticleSprite_Initialize(sprite, p->visualEffects7A0[0].orbitGraphics, 0);
    Effect_SetOrigin(sprite, -4, -4);
    SpriteDrawable_SelectTileFrame(sprite, p->visualEffects7A0[0].orbitGraphics, 16);
    sprite->flags |= 1;
    sprite->mode = 1;
    sprite->size = 20;
    p->visualEffects7D0[0].active = 0;
    p->visualEffects7D0[0].ticks = 0;
}

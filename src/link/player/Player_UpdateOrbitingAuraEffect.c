#include "global.h"
#include "player/player.h"

/* Tentative role: start/stop and orbit a companion effect around the actor. */
extern s16 gSineTable[];
void SpriteDrawable_SelectTileFrame(struct PlayerEffectSprite *, void *, s32);
static inline s32 scale(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
void Player_UpdateOrbitingAuraEffect(struct Player *p)
{
    if (p->orbitingEffect.active) {
        s32 angle;
        if (p->kind != PLAYER_KIND_CONTROLLED || !p->scriptStatus[1]) {
            p->orbitingEffect.sprite.flags |= 1;
            p->orbitingEffect.active = 0;
            return;
        }
        angle = (p->orbitingEffect.ticks * 5) & 255;
        p->orbitingEffect.sprite.position.unsignedCoordinates.x =
            p->body.position.x + scale(56 * gSineTable[(angle + 64) & 255]);
        p->orbitingEffect.sprite.position.unsignedCoordinates.y =
            scale(70 * gSineTable[angle]) + 350 + p->body.position.y;
        p->orbitingEffect.sprite.position.unsignedCoordinates.z =
            p->body.position.z - scale(56 * gSineTable[(angle + 64) & 255]);
        p->orbitingEffect.ticks++;
    } else if (p->kind == PLAYER_KIND_CONTROLLED && p->scriptStatus[1]) {
        p->orbitingEffect.sprite.position.coordinates = p->body.position;
        p->orbitingEffect.sprite.position.unsignedCoordinates.x += 56;
        p->orbitingEffect.sprite.position.unsignedCoordinates.y += 350;
        p->orbitingEffect.sprite.flags &= ~1;
        SpriteDrawable_SelectTileFrame(&p->orbitingEffect.sprite, p->orbitingEffectGraphics, 16);
        p->orbitingEffect.ticks = 0;
        p->orbitingEffect.active = 1;
    }
}

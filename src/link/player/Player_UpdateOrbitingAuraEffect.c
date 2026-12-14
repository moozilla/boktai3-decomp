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
    if (p->visualEffects7D0[0].active) {
        s32 angle;
        if (p->kind != 1 || !p->scriptStatus[1]) {
            p->visualEffects7D0[0].sprite.flags |= 1;
            p->visualEffects7D0[0].active = 0;
            return;
        }
        angle = (p->visualEffects7D0[0].ticks * 5) & 255;
        p->visualEffects7D0[0].sprite.position.unsignedCoordinates.x =
            p->body.position.x + scale(56 * gSineTable[(angle + 64) & 255]);
        p->visualEffects7D0[0].sprite.position.unsignedCoordinates.y =
            scale(70 * gSineTable[angle]) + 350 + p->body.position.y;
        p->visualEffects7D0[0].sprite.position.unsignedCoordinates.z =
            p->body.position.z - scale(56 * gSineTable[(angle + 64) & 255]);
        p->visualEffects7D0[0].ticks++;
    } else if (p->kind == 1 && p->scriptStatus[1]) {
        p->visualEffects7D0[0].sprite.position.coordinates = p->body.position;
        p->visualEffects7D0[0].sprite.position.unsignedCoordinates.x += 56;
        p->visualEffects7D0[0].sprite.position.unsignedCoordinates.y += 350;
        p->visualEffects7D0[0].sprite.flags &= ~1;
        SpriteDrawable_SelectTileFrame(&p->visualEffects7D0[0].sprite,
                                       p->visualEffects7A0[0].orbitGraphics, 16);
        p->visualEffects7D0[0].ticks = 0;
        p->visualEffects7D0[0].active = 1;
    }
}

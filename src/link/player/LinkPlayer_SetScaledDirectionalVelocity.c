#include "global.h"
#include "engine/math/math_shift.h"
#include "player/player.h"

extern s16 gSineTable[];

/* LinkPlayer_SetScaledDirectionalVelocity: same code as Player_SetDirectionalVelocity at another address (ported by relatives.py; provisional name) */
void LinkPlayer_SetScaledDirectionalVelocity(struct Player *p, s32 speed)
{
    s32 angle = ((p->facing + 5) & 7) << 5;

    p->body.motion.x = Math_ShiftTowardZero(gSineTable[(angle + 64) & 255] * speed, 12);
    p->body.motion.z = Math_ShiftTowardZero(gSineTable[angle] * speed, 12);
    if (p->surface.shape == 1) {
        if (p->body.motion.z < 0)
            p->body.motion.z = Math_ShiftTowardZero(p->body.motion.z * 40, 6);
        else
            p->body.motion.z = Math_ShiftTowardZero(p->body.motion.z * 52, 6);
    } else if (p->surface.shape == 2) {
        if (p->body.motion.x < 0)
            p->body.motion.x = Math_ShiftTowardZero(p->body.motion.x * 40, 6);
        else
            p->body.motion.x = Math_ShiftTowardZero(p->body.motion.x * 52, 6);
    }
}

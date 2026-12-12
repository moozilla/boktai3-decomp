#include "global.h"
#include "engine/input.h"

// Tentative result points animation; input skips to the completed display.
struct P {
    u8 pad[0x18];
    u32 timer;
    u8 state, entered;
    u8 pad1E[10];
    s16 points;
    u8 unknown2A[6];
    u8 digitResource[0x5F8 - 0x30]; /* 0x30 */
    u8 digits[1];                   /* 0x5F8 */
};
int Mod(int, int);
void Sound_PlaySong(int);
void Anim_DrawDecimalDigits(void *, void *, int, int, int, int, int, int, int);

void WirelessResultPanel_UpdatePointsReveal(struct P *p)
{
    int value;
    u8 *digits;
    if (p->entered)
        p->entered = 0;
    if (gPadState[0].pressed & JOY_EXCL_DPAD)
        p->timer = 128;
    if (p->timer <= 64) {
        value = (p->points * p->timer) >> 6;
        if ((u32)value > 9999)
            value = 9999;
        if (value && Mod(p->timer, 2) == 0)
            Sound_PlaySong(0x2A5);
    } else {
        value = p->points;
    }
    digits = p->digits;
    {
        int number = value;
        if (number > 9999)
            number = 9999;
        else if (number < 0)
            number = 0;
        Anim_DrawDecimalDigits(digits, p->digitResource, number, 4, 51, 104, 96, 8, 0);
    }
    if (p->timer > 127) {
        p->state = 4;
        p->entered = 1;
        p->timer = 0;
    } else {
        p->timer++;
    }
}

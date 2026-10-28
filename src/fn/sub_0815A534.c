#include "global.h"
struct S {
    u8 f[0x1c];
    s32 a;
};
extern struct S *gPlayers;
u32 PlayerCue_IsStateFour(void)
{
    u32 r;
    if (!gPlayers)
        goto z;
    if (gPlayers->a == 4)
        goto o;
z:
    r = 0;
    goto e;
o:
    r = 1;
e:
    return r;
}

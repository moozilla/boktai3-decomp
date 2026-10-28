#include "global.h"
struct S {
    u8 f[0x42c];
    u16 x;
};
extern struct S *gPlayers;
void Player_InitField42C(void)
{
    struct S *s = gPlayers;
    if (s)
        s->x = 1000;
}

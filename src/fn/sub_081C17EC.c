#include "global.h"
struct S {
    u8 f[0x500];
    u8 b[0x20];
    u8 pd[2];
    u16 h;
};
extern struct S *gPlayers;
void ControlPanel_ClearPlayerInputHistory(void)
{
    s32 i;
    for (i = 0; i <= 0x1f; i++)
        gPlayers->b[i] = 0;
    gPlayers->h = 0;
}

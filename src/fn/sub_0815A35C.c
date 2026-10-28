#include "global.h"
#include "render.h"

struct O0815A35C {
    u8 f0[0xD4];
    u32 fD4;
};
extern struct O0815A35C *gPlayers;

u32 Player_GetCollisionData(void)
{
    if (gPlayers == 0)
        return (u32)(gPaletteBankData + 0x540);
    return gPlayers->fD4;
}

#include "global.h"
u32 Script_GetKeywordValue(u32, u32);
extern u8 *gPlayers;
void Player_SetField434FromScript(void)
{
    u8 *p = gPlayers;
    if (p)
        *(u16 *)(p + 0x434) = Script_GetKeywordValue(0x70, 0);
}

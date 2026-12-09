#include "global.h"
#include "minigames/result_game/result_tutorial.h"
extern u16 gUnknown_03005260[];
extern int ResultGame_PlayerVelocityByLevel[];
extern u8 ResultGame_AccelerationDelayByLevel[], ResultGame_DecelerationByLevel[];
void ResultGame_UpdatePlayerMarker(struct ResultMenu *menu)
{
    u32 jump = gUnknown_03005260[1] & 1;
    if (jump) {
        menu->playerVelocity = ResultGame_PlayerVelocityByLevel[menu->level];
        Sound_PlaySong(0x3ec);
    } else if (menu->playerVelocity > 0) {
        menu->playerVelocity = 0;
        menu->accelerationDelay = 0;
    } else if (menu->accelerationDelay < ResultGame_AccelerationDelayByLevel[menu->level]) {
        menu->playerVelocity = 0;
        menu->accelerationDelay++;
    } else {
        menu->playerVelocity -= ResultGame_DecelerationByLevel[menu->level];
        if (menu->playerVelocity < -22)
            menu->playerVelocity = -22;
    }
    menu->playerPosition += menu->playerVelocity;
}

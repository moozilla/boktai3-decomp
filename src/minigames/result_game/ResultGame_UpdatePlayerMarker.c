#include "global.h"
#include "minigames/result_game/result_tutorial.h"
extern u16 gUnknown_03005260[];
extern int gResultGamePlayerVelocityByLevel[];
extern u8 gResultGameAccelerationDelayByLevel[], gResultGameDecelerationByLevel[];
void ResultGame_UpdatePlayerMarker(struct ResultMenu *menu)
{
    u32 jump = gUnknown_03005260[1] & 1;
    if (jump) {
        menu->playerVelocity = gResultGamePlayerVelocityByLevel[menu->level];
        Sound_PlaySong(0x3ec);
    } else if (menu->playerVelocity > 0) {
        menu->playerVelocity = 0;
        menu->accelerationDelay = 0;
    } else if (menu->accelerationDelay < gResultGameAccelerationDelayByLevel[menu->level]) {
        menu->playerVelocity = 0;
        menu->accelerationDelay++;
    } else {
        menu->playerVelocity -= gResultGameDecelerationByLevel[menu->level];
        if (menu->playerVelocity < -22)
            menu->playerVelocity = -22;
    }
    menu->playerPosition += menu->playerVelocity;
}

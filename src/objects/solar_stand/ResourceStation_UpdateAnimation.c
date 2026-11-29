#include "objects/solar_stand/resource_station.h"
#include "player/player.h"
void ResourceStation_UpdateAnimation(struct ResourceStation *station)
{
    struct Player *player = (void *)station->player;
    u32 mask = 64;
    if (player->statusFlags & mask) {
        switch ((station->animationFrame >> 1) & 3) {
            case 1:
                AnimData_SelectPaletteBank(station->graphics, 0x1B0);
                break;
            case 0:
            case 2:
                AnimData_SelectPaletteBank(station->graphics, 0x1AF);
                break;
            case 3:
                AnimData_SelectPaletteBank(station->graphics, 0x1AE);
                break;
        }
        station->animationFrame++;
    } else {
        if (station->animationFrame > 4)
            station->animationFrame = 4;
        if (station->animationFrame) {
            AnimData_SelectPaletteBank(station->graphics, 0x1AF);
            station->animationFrame--;
        } else {
            AnimData_SelectPaletteBank(station->graphics, 0x1AE);
            station->animationFrame = 0;
        }
    }
}

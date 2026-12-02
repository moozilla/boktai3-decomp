#include "objects/solar_stand/resource_station.h"
#include "player/player.h"
void ResourceStation_TransferStoredResource(struct ResourceStation *station)
{
    u32 *playerSlot = (u32 *)&station->player;
    struct Player *player = (void *)*playerSlot;
    if (player->tetherMode == 8) {
        u32 m = 0x40;
        if (player->statusFlags & m) {
            s32 *balance = &gGameState->unk77C;
            s32 stored = *balance;
            if (stored > 0 && station->player->currentStatB < station->player->maximumStatB) {
                *balance = stored - 1;
                station->player->currentStatB++;
            }
        }
    } else {
        AnimData_SelectPaletteBank(station->graphics, 0x1ae);
        station->state = 0;
    }
    station->nearby = 1;
}

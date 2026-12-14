#include "objects/solar_stand/resource_station.h"
#include "player/player.h"
void Player_BeginResourceStationInteraction(struct Player *, struct ContactPosition *, s32);
static inline bool32 ResourceStation_IsBlocked(void)
{
    if (gPlayerPassageState && gPlayerInteractionMode == 5)
        return TRUE;
    return FALSE;
}
void ResourceStation_CheckInteraction(struct ResourceStation *station)
{
    s32 x, z;

    if (station->player->body.position.y == station->triggerPosition.y) {
        x = abs(station->player->body.position.x - station->triggerPosition.x);
        z = abs(station->player->body.position.z - station->triggerPosition.z);
        if (x > 128 || z > 128) {
            station->nearby = 0;
            return;
        }
        if (station->player->kind != 1) {
            station->nearby = 0;
            return;
        }
        station->nearby = 1;
        if (!ResourceStation_IsBlocked()) {
            if (station->player->actionMode == 3)
                return;
            if (station->player->actionMode == 4)
                return;
            if (station->player->actionMode == 5)
                return;
            if (station->player->modeChangePending || !(station->player->inputKeys->pressed & 1) ||
                station->player->tetherMode != 7)
                return;
            Player_BeginResourceStationInteraction(station->player, (void *)&station->triggerPosition,
                                                   station->interactionVariant);
            station->state = 1;
        }
        return;
    }
    station->nearby = 0;
}

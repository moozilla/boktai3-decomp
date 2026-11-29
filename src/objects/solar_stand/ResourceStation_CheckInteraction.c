#include "objects/solar_stand/resource_station.h"
void Player_BeginResourceStationInteraction(struct ResourceStationPlayer *,
                                            struct ResourceStationPosition *, u32);
static inline bool32 ResourceStation_IsBlocked(void)
{
    if (gPlayerPassageState && gPlayerInteractionMode == 5)
        return TRUE;
    return FALSE;
}
void ResourceStation_CheckInteraction(struct ResourceStation *station)
{
    s32 x, z;

    if (station->player->position.y == station->triggerPosition.y) {
        x = abs(station->player->position.x - station->triggerPosition.x);
        z = abs(station->player->position.z - station->triggerPosition.z);
        if (x > 128 || z > 128) {
            station->nearby = 0;
            return;
        }
        if (station->player->stateTag != 1) {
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
            if (station->player->busy || !(station->player->inputKeys[1] & 1) ||
                station->player->action != 7)
                return;
            Player_BeginResourceStationInteraction(station->player, &station->triggerPosition,
                                                   station->interactionVariant);
            station->state = 1;
        }
        return;
    }
    station->nearby = 0;
}

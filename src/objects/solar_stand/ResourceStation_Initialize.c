#include "objects/solar_stand/resource_station.h"
#include "player/player.h"
s32 ResourceStation_Initialize(struct ResourceStation *station, u32 scriptHandle, u32 unused)
{
    struct ResourceStationPlayer *player = (struct ResourceStationPlayer *)gPlayers[0];

    station->player = player;
    if (!player)
        return -1;
    station->scriptHandle = scriptHandle;
    ResourceStation_InitializeSprite(station);
    ResourceStation_SetTriggerPosition(station);
    ResourceStation_InitializeCollider(station);
    ResourceStation_InitializeDigits(station);
    station->state = 0;
    station->nearby = 0;
    station->digitsVisible = 0;
    station->animationFrame = 0;
    if (station->sprite.flags & 4)
        station->interactionVariant = 7;
    else
        station->interactionVariant = 1;
    return 0;
}

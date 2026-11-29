#include "objects/solar_stand/resource_station.h"
void ResourceStation_SetTriggerPosition(struct ResourceStation *station)
{
    station->triggerPosition = station->sprite.position;
    if (station->sprite.flags & 4)
        station->triggerPosition.x += 0x100;
    else
        station->triggerPosition.z += 0x100;
}

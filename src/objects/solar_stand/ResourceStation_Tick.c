#include "objects/solar_stand/resource_station.h"
u32 ResourceStation_Tick(struct ResourceStation *station)
{
    ResourceStation_ReadDisplayCommands(station);
    switch (station->state) {
        case 0:
            ResourceStation_CheckInteraction(station);
            break;
        case 1:
            ResourceStation_TransferStoredResource(station);
            break;
    }
    ResourceStation_UpdateAnimation(station);
    ResourceStation_UpdateDigits(station);
    return 0;
}

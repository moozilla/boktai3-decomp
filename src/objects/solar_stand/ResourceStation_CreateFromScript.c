#include "objects/solar_stand/resource_station.h"
struct ResourceStation *ResourceStation_CreateFromScript(u32 a, u32 b)
{
    struct ResourceStation *station = Task_Create(8, sizeof(struct ResourceStation));
    if (station) {
        Task_SetCallbacks(station, (void (*)(void *))ResourceStation_Tick,
                          (void (*)(void *))ResourceStation_Destroy);
        if (ResourceStation_Initialize(station, a, b) < 0) {
            Task_Kill(station);
            return 0;
        }
    }
    return station;
}

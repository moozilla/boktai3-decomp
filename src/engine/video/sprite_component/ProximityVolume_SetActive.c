#include "global.h"
#include "engine/video/proximity_volume.h"
// sets volume->active to 1; sits between ProximityVolume_DispatchUpdate and ProximityVolume_ClearLatch

u32 ProximityVolume_SetActive(struct ProximityVolume *volume)
{
    volume->active = 1;
}

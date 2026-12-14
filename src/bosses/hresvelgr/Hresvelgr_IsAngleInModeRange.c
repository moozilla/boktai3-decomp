#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

/* Whether the bearing to the player lies in the half circle of Hresvelgr's side: side 0 takes
 * bearings 0x41-0xBF, side 1 0x81-0xFF. */
u32 Hresvelgr_IsAngleInModeRange(struct HresvelgrTravelActor *actor)
{
    u32 angle = actor->base.playerBearings[0];
    switch (actor->side) {
        case 0:
            if (angle - 0x41 <= 0x7E)
                return 1;
            break;
        case 1:
            if (angle - 0x81 <= 0x7E)
                return 1;
            break;
    }
    return 0;
}

#include "global.h"
#include "link/wireless/scene_pool.h"
s32 CoffinBike_GetHorizontalBounds(s32 index, s32 *left, s32 *right)
{
    if (index <= 1) {
        struct ScenePoolPlayer *bike = gParticipantActors[index];
        if (bike) {
            s32 x = bike->position[0];
            *left = x - ((bike->viewportOriginX >> 12) << 12);
            *right = *left + (240 << 12);
            return 0;
        } else {
            *left = 0;
            *right = 0;
            return -1;
        }
    } else {
        *left = 0;
        *right = 0;
        return -1;
    }
}

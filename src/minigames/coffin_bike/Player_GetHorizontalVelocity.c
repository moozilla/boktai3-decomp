#include "link/wireless/scene_pool.h"
#include "global.h"
s32 Player_GetHorizontalVelocity(s32 i)
{
    if (i <= 1 && gParticipantActors[i])
        return gParticipantActors[i]->motionHeight;
    return 0;
}

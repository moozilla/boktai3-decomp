#include "minigames/coffin_bike/coffin_bike.h"
#include "global.h"
u32 Player_GetHorizontalVelocity(s32 i)
{
    if (i <= 1 && gParticipantActors[i])
        return ((struct CoffinBike *)gParticipantActors[i])->height;
    return 0;
}

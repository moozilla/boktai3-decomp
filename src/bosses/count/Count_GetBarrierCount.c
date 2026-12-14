#include "global.h"
#include "bosses/count/count.h"

struct Count *SceneActors_GetBySlot(u32);

u8 Count_GetBarrierCount(void)
{
    struct Count *actor = SceneActors_GetBySlot(0);
    u8 count;
    if (actor)
        count = actor->barrierCount;
    else
        count = 0;
    return count;
}

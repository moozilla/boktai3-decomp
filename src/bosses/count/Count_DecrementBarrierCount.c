#include "global.h"
#include "bosses/count/count.h"

struct Count *SceneActors_GetBySlot(u32);

void Count_DecrementBarrierCount(void)
{
    struct Count *count = SceneActors_GetBySlot(0);
    if (count && count->barrierCount)
        count->barrierCount--;
}

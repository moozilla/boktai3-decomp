#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void *SceneActors_GetBySlot(u32);

struct ContactPosition *Ratatosk_GetPosition(void)
{
    struct Ratatosk *actor = SceneActors_GetBySlot(4);
    return &actor->base.body.position;
}

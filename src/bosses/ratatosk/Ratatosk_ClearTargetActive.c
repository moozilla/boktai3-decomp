#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Free target slot INDEX of the Ratatosk in scene-actor slot 4 (the sibling of
 * Ratatosk_ClearOrbPointActive, which frees a sun-orb point). */
struct Ratatosk *SceneActors_GetBySlot(u32);

void Ratatosk_ClearTargetActive(s32 index)
{
    struct Ratatosk *ratatosk = SceneActors_GetBySlot(4);
    ratatosk->targets[index].active = 0;
}

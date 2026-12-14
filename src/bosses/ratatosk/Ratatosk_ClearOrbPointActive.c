#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Free sun-orb point INDEX of the Ratatosk in scene-actor slot 4 (the sibling of
 * Ratatosk_ClearTargetActive, which frees a target slot). */
struct Ratatosk *SceneActors_GetBySlot(s32);

void Ratatosk_ClearOrbPointActive(s32 index)
{
    struct Ratatosk *ratatosk = SceneActors_GetBySlot(4);
    ratatosk->orbPoints[index].active = 0;
}

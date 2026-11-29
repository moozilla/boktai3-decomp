#include "objects/warp_circle/warp_circle.h"
void WarpCircle_EmitFallingParticles(struct WarpCircle *actor)
{
    if (actor->frame <= 31 && !(actor->frame & 3))
        WarpCircle_InitFallingParticle(&actor->particles[actor->frame >> 2], &actor->world);
    actor->frame++;
    if (actor->frame == 64)
        WarpCircle_SetUpdate(actor, WarpCircle_RetractToIdle);
}

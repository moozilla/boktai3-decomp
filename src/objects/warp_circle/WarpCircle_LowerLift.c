#include "objects/warp_circle/warp_circle.h"
void WarpCircle_LowerLift(struct WarpCircle *actor)
{
    if (actor->lift > 1)
        actor->lift -= 2;
    else
        actor->lift = 0;
    actor->sprite.position.y = actor->world.y + actor->lift;
    if (!actor->lift) {
        actor->sprite.flags &= ~0x200;
        actor->sprite.renderMode = 3;
        actor->shadow.flags |= 1;
        WarpCircle_SetUpdate(actor, WarpCircle_ExtendSegments);
    }
}

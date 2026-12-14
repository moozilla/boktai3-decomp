#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "ui/hud/scene_indicator.h"
struct PackedVec {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
s32 Ratatosk_ProcessDefeatState(struct Ratatosk *p)
{
    if (p->base.health <= 0 && p->base.vulnerable) {
        Ratatosk_SetFlags(p, 2);
        Ratatosk_StartReaction(p, Ratatosk_UpdateDefeatSequence, 15);
    }
    p->base.vulnerable = 0;
    if (Ratatosk_TestFlags(p, 2)) {
        Ratatosk_StartAction(p, RATATOSK_MODE_INACTIVE, 0, RATATOSK_INACTIVE_WAIT);
    } else if (p->base.actionFlags & 1) {
        Ratatosk_StartAction(p, RATATOSK_MODE_INACTIVE, 0, RATATOSK_INACTIVE_HELD);
    } else {
        return 0;
    }
    return 1;
}

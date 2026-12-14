#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "ui/hud/scene_indicator.h"
struct PackedVec {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
void Ratatosk_UpdateDefeatSequence(struct Ratatosk *, s32);
s32 Ratatosk_ProcessDefeatState(struct Ratatosk *p)
{
    if (p->health <= 0 && p->vulnerable) {
        Ratatosk_SetFlags(p, 2);
        Ratatosk_StartReaction(p, (void (*)(void))Ratatosk_UpdateDefeatSequence, 15);
    }
    p->vulnerable = 0;
    if (Ratatosk_TestFlags(p, 2)) {
        Ratatosk_StartAction(p, RATATOSK_MODE_INACTIVE, 0, RATATOSK_INACTIVE_WAIT);
    } else if (p->flags & 1) {
        Ratatosk_StartAction(p, RATATOSK_MODE_INACTIVE, 0, RATATOSK_INACTIVE_HELD);
    } else {
        return 0;
    }
    return 1;
}

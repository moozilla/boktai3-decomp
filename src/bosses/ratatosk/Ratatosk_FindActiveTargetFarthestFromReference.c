#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
// Returns the active target slot with the largest anchor distance

s32 Ratatosk_FindActiveTargetFarthestFromReference(struct Ratatosk *self)
{
    s32 selected = -1;
    u32 maximum = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (self->targets[i].active == 1 && self->targets[i].anchorDistance >= maximum) {
            maximum = self->targets[i].anchorDistance;
            selected = i;
        }
    }
    return selected;
}

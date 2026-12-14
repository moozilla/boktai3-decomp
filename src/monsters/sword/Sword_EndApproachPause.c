#include "monsters/sword/phase_object.h"

void Sword_UpdateTrailingMembers(struct PhaseObject *);
void Sword_ApproachTarget(struct PhaseObject *);
void Sword_EndApproachPause(struct PhaseObject *p)
{
    s32 i;

    if (!(p->frame & 3)) {
        if (--p->countdown == 0) {
            p->turnSpeed = -p->turnSpeed;
            PhaseObject_EnterMode(p, 1, SWORD_MODE_APPROACH);
            p->update = Sword_UpdateTrailingMembers;
            for (i = 0; i < 4; i++) {
                p->entries[i].flags |= 1;
                p->memberCollidersA[i].flags |= 4;
                p->memberCollidersB[i].flags |= 4;
            }
            p->secondaryTransition = Sword_ApproachTarget;
        }
    }
}

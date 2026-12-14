#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartAnimation(void *, void *, void *, int, int, int);
void Ratatosk_MoveStandTranslucent(struct Ratatosk *p, s32 elapsed)
{
    struct Ratatosk *self = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked) {
            Ratatosk_SetFacing(p, p->base.savedFacing);
        }
        SceneActors_StartAnimation(p, &p->animation, &p->animationResource, 32, 0, 4);
        p->interval = 60;
    }
    Ratatosk_SetFlags(p, 0x40000);
    if (elapsed >= self->interval)
        p->base.actionFinished = 1;
}

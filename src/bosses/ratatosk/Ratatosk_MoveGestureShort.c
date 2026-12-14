#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartAnimation(void *, void *, void *, int, int, int);
void Ratatosk_MoveGestureShort(struct Ratatosk *p, s32 elapsed)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked)
            Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartAnimation(p, &p->animation, &p->animationResource, 33, 1, 4);
    }
    if (elapsed > 16)
        p->base.actionFinished = 1;
}

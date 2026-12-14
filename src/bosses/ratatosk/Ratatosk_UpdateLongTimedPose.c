#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartAnimation(void *, void *, void *, int, int, int);
void Ratatosk_UpdateLongTimedPose(struct Ratatosk *p, s32 timer)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartAnimation(p, &p->animation, &p->animationResource, 0x21, 2, 4);
        p->interval = 120;
    }
    if (timer >= p->interval)
        p->base.actionFinished = 1;
}

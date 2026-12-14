#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Ratatosk field and state interpretations are provisional (low confidence). */
void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_UpdateEightDirectionAnimation(struct Ratatosk *p, s32 frame)
{
    struct Ratatosk *q = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked) {
            Ratatosk_SetFacing(p, p->base.savedFacing);
        }
        SceneActors_StartEightDirectionAnimation(p, &p->animation, &p->animationResource, 2, 1, 1,
                                                 4);
    } else
        SceneActors_StartEightDirectionAnimation(p, &p->animation, &p->animationResource, 2, 1, 1,
                                                 1);
    q->scaleX = 960;
    q->scaleZ = 1440;
    q->scaleMode = 1;
    Ratatosk_SetFlags(p, 0x100000);
    if (!(u8)Callback_InvokeActor(p, p->base.actionTryUpdate)) {
        Ratatosk_SetFlags(p, 0x40);
        if (frame >= q->interval && !p->base.locked)
            p->base.actionFinished = 1;
    }
}

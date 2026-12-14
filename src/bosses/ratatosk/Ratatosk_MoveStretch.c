#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveStretch(struct Ratatosk *p, s32 tick)
{
    struct Ratatosk *q = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked) {
            Ratatosk_SetFacing(p, p->base.savedFacing);
        }
        if (q->scaleMode == 0) {
            q->scaleMode = 1;
            q->scaleSpeed = 0x20;
            SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0, 2, 1,
                                                  4);
        } else {
            q->scaleMode = 0;
            q->scaleSpeed = -32;
            SceneActors_StartEightDirectionAnimation(p, &p->animation, &p->animationResource, 2, 1,
                                                     1, 4);
        }
    }
    if ((u8)Callback_InvokeActor(p, p->base.actionTryUpdate))
        return;
    if (q->scaleMode == 0) {
        q->scaleX = q->scaleX * 3 >> 2;
        q->scaleZ = q->scaleZ * 0x3a >> 6;
    } else {
        q->scaleX = (q->scaleX * 0x3a + 0x1680) >> 6;
        q->scaleZ = (q->scaleZ * 0x30 + 0x5a00) >> 6;
    }
    if (q->scaleMode == 1) {
        if (tick > 9)
            SceneActors_StartEightDirectionAnimation(p, &q->animation, &q->animationResource, 2, 2,
                                                     1, 4);
        else
            SceneActors_StartDirectionalAnimation(p, &q->animation, &q->animationResource, 0, 2, 1,
                                                  1);
    } else if (q->distance > 0x13f) {
        SceneActors_StartEightDirectionAnimation(p, &q->animation, &q->animationResource, 2, 2, 1,
                                                 4);
    } else {
        SceneActors_StartDirectionalAnimation(p, &q->animation, &q->animationResource, 0, 2, 1, 1);
    }
    Ratatosk_SetFlags(p, 0x40);
    if (tick > 0x2f) {
        if (q->scaleMode == 0) {
            q->scaleX = 0;
            q->scaleZ = 0;
        } else {
            q->scaleX = 960;
            q->scaleZ = 1440;
        }
        p->base.actionFinished = 1;
    }
}

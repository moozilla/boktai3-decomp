#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveStand(struct Ratatosk *p, s32 elapsed)
{
    struct Ratatosk *self = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0, 1, 1, 4);
    } else {
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0, 1, 1, 1);
    }
    self->scaleX = 0;
    self->scaleZ = 0;
    self->scaleMode = 0;
    Ratatosk_SetFlags(p, 0x100000);
    if (!(u8)Callback_InvokeActor(p, p->base.actionTryUpdate)) {
        if (elapsed >= self->interval && !p->base.locked)
            p->base.actionFinished = 1;
        Ratatosk_SetFlags(p, 0x10);
    }
}

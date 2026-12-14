#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Ratatosk field and state interpretations are provisional (low confidence). */
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);

void Ratatosk_UpdateDirectionalAnimation(struct Ratatosk *self, s32 frame)
{
    struct Ratatosk *actor = self;

    if (self->base.actionChanged) {
        self->base.actionChanged = 0;
        if (self->base.locked)
            Ratatosk_SetFacing(self, self->base.savedFacing);
        SceneActors_StartDirectionalAnimation(self, &self->animation, &self->animationResource, 0,
                                              1, 1, 4);
    } else {
        SceneActors_StartDirectionalAnimation(self, &self->animation, &self->animationResource, 0,
                                              1, 1, 1);
    }
    actor->scaleX = 0;
    actor->scaleZ = 0;
    actor->scaleMode = 0;
    Ratatosk_SetFlags(self, 0x100000);
    if (!(u8)Callback_InvokeActor(self, self->base.actionTryUpdate)) {
        if (frame >= actor->interval && !self->base.locked)
            self->base.actionFinished = 1;
        if (!self->base.actionPhase)
            Ratatosk_SetFlags(self, 0x10);
        Ratatosk_SetFlags(self, 0x40);
    }
}

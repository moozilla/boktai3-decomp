#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Sound_PlaySongChecked(u32);
void SceneActors_StartAnimation(void *, void *, void *, int, int, int);
void Ratatosk_UpdateTimedPoseVariant(struct Ratatosk *p, s32 timer)
{
    struct Ratatosk *p2 = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked)
            Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartAnimation(p, &p->animation, &p->animationResource, 0x20, 0, 4);
        p->interval = 60;
    }
    if (timer >= p2->interval)
        p->base.actionFinished = 1;
}

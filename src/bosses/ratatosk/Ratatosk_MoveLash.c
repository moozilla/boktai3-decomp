#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveLash(struct Ratatosk *p, s32 elapsed)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked)
            Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 7, 2, 3, 4);
        Sound_PlaySong(0x565);
    }
    if (elapsed > 56)
        p->base.actionFinished = 1;
}

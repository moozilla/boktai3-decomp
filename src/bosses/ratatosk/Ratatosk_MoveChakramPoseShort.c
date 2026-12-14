#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveChakramPoseShort(struct Ratatosk *p, s32 elapsed)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Ratatosk_SetFacing(p, p->base.playerBearings[0]);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 13, 2, 1, 1);
    }
    if (elapsed > 30)
        p->base.actionFinished = 1;
}

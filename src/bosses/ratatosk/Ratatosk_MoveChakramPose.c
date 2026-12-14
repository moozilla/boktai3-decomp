#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveChakramPose(struct Ratatosk *p, int tick)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Ratatosk_SetFacing(p, p->base.playerBearings[0]);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 13, 1, 1, 4);
    }
    if (tick > 19) {
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 13, 0, 1, 1);
        p->base.actionFinished = 1;
    }
}

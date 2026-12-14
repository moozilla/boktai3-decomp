#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveHurtPose(struct Ratatosk *p, int tick)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 26, 1, 1, 4);
        p->actionCounter = 0;
        p->scaleX = 0;
        p->scaleZ = 0;
        p->scaleMode = 0;
    }
    if (tick == 35) {
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 17, 0, 4, 4);
        p->base.actionFinished = 1;
    }
}

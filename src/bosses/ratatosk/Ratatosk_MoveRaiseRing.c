#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_MoveRaiseRing(struct Ratatosk *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked)
            Ratatosk_SetFacing(p, p->base.savedFacing);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 8, 1, 3, 4);
        if (p->paletteToggle) {
            SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 8, 1, 3,
                                                  4);
            Ratatosk_SetPaletteEffect(p, 4, 500, 5);
        } else {
            SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 8, 0, 3,
                                                  4);
        }
        p->scaleX = 0;
        p->scaleZ = 0;
        p->scaleMode = 0;
    }
}

#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void AnimatedHazard_Create(void *, int, int);
void CountMove_HazardAttack(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 26;
        else
            sequence = 64;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
        Sound_PlaySongChecked(856);
    }
    if (!p->actionTryUpdate(p) && !p->actionReset(p)) {
        if (tick == 16) {
            AnimatedHazard_Create(&p->targetPosition, 1, 60);
            Sound_PlaySongChecked(849);
        }
        if (count->animation.status & 2)
            p->actionFinished = 1;
    }
}

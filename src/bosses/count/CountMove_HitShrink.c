#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void Count_ResetPaletteBlend(void *);

void CountMove_HitShrink(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        SceneActors_SetFacing(p, p->bodyDirection);
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 11;
        else
            sequence = 49;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
        Count_ResetPaletteBlend(p);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    SceneActorState_SetFlags(p, 0x40);
    if (count->hoverMin > 23)
        count->hoverMin -= 24;
    else
        count->hoverMin = 0;
    if (count->hoverMax > 23)
        count->hoverMax -= 24;
    else
        count->hoverMax = 0;
}

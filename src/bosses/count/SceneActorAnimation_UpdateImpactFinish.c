#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void SceneActorAnimation_UpdateImpactFinish(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    u8 reset;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 24;
        else
            sequence = 62;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 1, 1, 4);
        Count_StartPaletteBlend(count, 1, 827, 5);
        Sound_PlaySongChecked(838);
        Sound_PlaySongChecked(1334);
    }
    Count_ClearPendingDamage(count);
    SceneActorState_SetFlags(p, 12);
    reset = p->actionReset(p);
    if (!reset && tick > 31) {
        p->actionFinished = 1;
        count->hoverMin = 0;
        count->hoverMax = 0;
        count->floating = 0;
    }
}

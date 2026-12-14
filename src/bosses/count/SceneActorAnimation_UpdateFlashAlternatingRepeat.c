#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

void BackgroundFlash_BeginAlternating(void *);

void SceneActorAnimation_UpdateFlashAlternatingRepeat(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        u8 cleared;
        p->actionChanged = 0;
        cleared = p->actionChanged;
        if (count->formFlags & 1)
            sequence = 28;
        else
            sequence = 66;
        SceneActors_StartDirectionalAnimation(p, &count->animation, &count->animationResource,
                                              sequence, 2, 1, 0);
        SceneActors_UpdateAnimation(p, &count->animation, &count->animationResource);
        BackgroundFlash_BeginAlternating(count->backgroundFlash);
        if (count->fightKind == 1)
            Sound_PlaySongChecked(900);
        Sound_PlaySongChecked(886);
        count->flashTimer = count->queuedFlashFrames;
        count->flashRequest = cleared;
    }
    if (p->actionTryUpdate(p)) {
        if (tick <= 32)
            Count_StartPaletteBlend(count, 2, 826, 5);
    } else {
        SceneActorState_SetFlags(p, 0x40);
        if (!p->actionReset(p)) {
            if (tick == 32)
                Count_StartPaletteBlend(count, 2, 826, 5);
            if (count->animation.status & 2)
                p->actionFinished = 1;
        }
    }
}

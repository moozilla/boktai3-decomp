#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"

void SceneActors_StopBackgroundFlash(void *);
void BackgroundFlash_BeginAppearance(void *);

void SceneActorAnimation_UpdateFlashWindup(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 26;
        else
            sequence = 64;
        SceneActors_StartDirectionalAnimation(p, &count->animation, (int)&count->animationResource,
                                              sequence, 2, 1, 4);
        Count_StartPaletteBlend(count, 1, 826, 5);
        count->hitCount = 0;
        Sound_PlaySongChecked(851);
        Sound_PlaySongChecked(887);
    }
    if (count->fightKind != 3)
        SceneActorState_SetFlags(p, 0x100000);
    if (count->unknown382) {
        count->shakeStrength = tick >> 6;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        count->shakeAngle = *(u16 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
    }
    if (count->animation.frameIndex == 5)
        count->animation.elapsed = 0;
    if (p->actionTryUpdate(p)) {
        Count_StartPaletteBlend(count, 2, 826, 5);
        SceneActors_StopBackgroundFlash(count);
    } else {
        SceneActorState_SetFlags(p, 0x40);
        if (!p->actionReset(p)) {
            if (tick == 10)
                BackgroundFlash_BeginAppearance(count->backgroundFlash);
            if (count->animation.frameIndex == 2 && !count->animation.elapsed)
                Sound_PlaySongChecked(849);
            if (tick > count->flashWindupFrames)
                p->actionFinished = 1;
        }
    }
}

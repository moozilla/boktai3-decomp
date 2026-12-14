#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"
#include "engine/video/render.h"

void PolarInterpolation_SetCurrentFromPoint(void *, void *);
void PolarInterpolation_SetTarget(void *, void *, int);
int Interp_Step(void *, void *);
int SceneActorGraphics_GetResourceId(void *);
void TemporaryAnimationPool_CreateEntry(void *, int, int, int, void *);

void SceneActorAnimation_UpdateChargeApproach(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        int sequence;
        p->actionChanged = 0;
        if (count->formFlags & 1)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation, &count->animationResource,
                                                 sequence, 1, 1, 4);
        PolarInterpolation_SetCurrentFromPoint(&count->motion, &body->position);
        PolarInterpolation_SetTarget(&count->motion, &count->snapPosition,
                     count->approachFrames);
        if (count->approachFrames <= 64)
            Sound_PlaySongChecked(840);
        else
            Sound_PlaySongChecked(841);
    } else {
        int sequence;
        if (count->formFlags & 1)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation, &count->animationResource,
                                                 sequence, 1, 1, 1);
    }
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 64);
        if (!p->actionReset(p)) {
            if (!(tick & 3))
                TemporaryAnimationPool_CreateEntry(
                    &count->animation, 8, 0x200, 0x9000,
                    gPaletteBankData + SceneActorGraphics_GetResourceId(count) * 32);
            if (Interp_Step(&count->motion, &body->position))
                p->actionFinished = 1;
        }
    }
}

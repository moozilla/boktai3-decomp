#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/video/render.h"
void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void PolarInterpolation_SetCurrentFromPoint(void *, void *);
void PolarInterpolation_SetTarget(void *, void *, int);
int Interp_Step(void *, void *);
int Ratatosk_GetBasePaletteBank(void *);
void TemporaryAnimationPool_CreateEntry(void *, int, int, int, void *);
void Ratatosk_MoveDash(struct Ratatosk *p, int tick)
{
    struct Ratatosk *p2 = p;
    struct SceneActorBody *body = &p->base.body;
    Ratatosk_SetFacing(p, p->base.playerBearings[0]);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartEightDirectionAnimation(p, &p->animation, &p->animationResource, 2, 1, 1,
                                                 4);
        PolarInterpolation_SetCurrentFromPoint(&p->motionPath, &p->base.body.position);
        PolarInterpolation_SetTarget(&p->motionPath, &p->destination, p->duration);
        if (p->duration <= 64)
            Sound_PlaySong(0x567);
        else
            Sound_PlaySong(0x56c);
    } else {
        SceneActors_StartEightDirectionAnimation(p, &p->animation, &p->animationResource, 2, 1, 1,
                                                 1);
    }
    if (!(u8)Callback_InvokeActor(p, p->base.actionTryUpdate)) {
        if (!(tick & 3)) {
            int id = Ratatosk_GetBasePaletteBank(p2);
            u8 *data = gPaletteBankData + id * 32;
            TemporaryAnimationPool_CreateEntry(&p2->animation, 8, 0x200, 0xe011, data);
        }
        if (p2->duration <= 0x20) {
            Ratatosk_SetFlags(p, 0x40000);
            p->base.actionFlags |= 8;
            p->base.actionFlags |= 4;
        }
        if (p2->duration > 0x3f && p->base.actionPhase != RATATOSK_ATTACK_SUN_ORB_RELOCATION &&
            p->base.actionPhase != RATATOSK_ATTACK_SHADOW_PUPPETEER) {
            Ratatosk_SetFlags(p, 0x40);
        }
        if (Interp_Step(&p2->motionPath, &body->position))
            p->base.actionFinished = 1;
    }
}

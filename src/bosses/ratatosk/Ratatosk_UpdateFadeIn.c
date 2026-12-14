#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
s32 Ratatosk_GetSelectedPointIndex(void);
void ScaledShadow_Disable(void *);
void ScaledShadow_Enable(void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void SlotController_SetSlotFlag2(s32);
void Ratatosk_UpdateFadeIn(struct Ratatosk *p, s32 timer)
{
    struct AnimSprite *animation;
    struct AnimSprite *faded;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        ScaledShadow_Disable(&p->shadow);
        animation = &p->animation;
        SceneActors_StartUnmirroredAnimation(p, animation, &p->animationResource, 0x19, 1, 4);
        animation->flags |= 2;
        p->fade = 0;
        Sound_PlaySong(0x573);
    }
    p->fade += 2;
    p->animation.scaleX = p->fade;
    p->animation.scaleY = p->fade;
    if (p->base.locked)
        p->animation.position.y += 0x80;
    Ratatosk_SetFlags(p, 0x8000c);
    SlotController_SetSlotFlag2(Ratatosk_GetSelectedPointIndex());
    if (timer > 299 || p->fade > 63) {
        p->fade = 64;
        faded = &p->animation;
        faded->flags &= ~2;
        ScaledShadow_Enable(&p->shadow);
        p->base.actionFinished = 1;
    }
    Callback_InvokeActor(p, p->base.actionTryUpdate);
}

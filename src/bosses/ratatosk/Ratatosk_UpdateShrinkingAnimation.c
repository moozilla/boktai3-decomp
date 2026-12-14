#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

s32 Ratatosk_GetSelectedPointIndex(void);
void ScaledShadow_Disable(void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void SlotController_SetSlotFlag2(s32);
void Ratatosk_UpdateShrinkingAnimation(struct Ratatosk *p, s32 frame)
{
    struct AnimSprite *animation;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        ScaledShadow_Disable(&p->shadow);
        animation = &p->animation;
        SceneActors_StartUnmirroredAnimation(p, animation, &p->animationResource, 25, 1, 4);
        animation->flags |= 2;
        p->fade = 64;
        Sound_PlaySong(0x572);
    }
    p->fade -= 2;
    p->animation.scaleX = p->fade;
    p->animation.scaleY = p->fade;
    if (p->base.locked)
        p->animation.position.y += 128;
    Ratatosk_SetFlags(p, 0x8000c);
    SlotController_SetSlotFlag2(Ratatosk_GetSelectedPointIndex());
    if (frame > 299 || p->fade <= 1) {
        p->fade = 1;
        Ratatosk_SetFlags(p, 16);
        p->base.actionFinished = 1;
    }
    Callback_InvokeActor(p, p->base.actionTryUpdate);
}

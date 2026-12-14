#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Sound_PlaySongChecked(u32);
void Ratatosk_UpdateDirectionalRecovery(struct Ratatosk *p, s32 timer)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Ratatosk_SetFacing(p, p->targetAngle + 0x80);
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 0x1d, 0, 1,
                                              4);
        Sound_PlaySongChecked(0x55f);
    }
    p->frameDamage = 0;
    p->motionFlag = 0;
    Ratatosk_SetFlags(p, 12);
    if (!(u8)Callback_InvokeActor(p, p->base.actionReset) && timer > 19)
        p->base.actionFinished = 1;
}

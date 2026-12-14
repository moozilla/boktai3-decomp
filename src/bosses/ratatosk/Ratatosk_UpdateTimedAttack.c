#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Ratatosk field and state interpretations are provisional (low confidence). */
void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void Ratatosk_UpdateTimedAttack(struct Ratatosk *p, s32 frame)
{
    Ratatosk_SetFacing(p, p->base.playerBearings[0]);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 9, 2, 3, 4);
        Sound_PlaySong(0x55c);
    }
    if (frame == 13)
        Sound_PlaySong(0x565);
    if (frame >= 13 && frame <= 25 && p->base.actionPhase != RATATOSK_ATTACK_PUPPETEER)
        Ratatosk_SetFlags(p, 0x20000);
    if (frame > 37)
        p->base.actionFinished = 1;
    Callback_InvokeActor(p, p->base.actionTryUpdate);
}

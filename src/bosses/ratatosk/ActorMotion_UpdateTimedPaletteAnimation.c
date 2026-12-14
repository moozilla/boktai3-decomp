#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);
void PaletteEffect_RefreshPalette(void *);
void Player_ClearScriptToggle(void);
void ActorMotion_UpdateTimedPaletteAnimation(struct Ratatosk *p, s32 frame)
{
    struct Ratatosk *q = p;
    Ratatosk_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        p->actionChanged = 0;
        SceneActors_StartDirectionalAnimation(p, &p->animation, &p->animationResource, 8, 1, 3, 4);
        Ratatosk_SetPaletteEffect(p, 4, 500, 5);
        q->scaleX = 0;
        q->scaleZ = 0;
        q->scaleMode = 0;
        if (frame <= 299)
            goto updateFlags;
    } else if (frame <= 299)
        goto updateFlags;

    p->actionFinished = 1;
    PaletteEffect_RefreshPalette(q);
updateFlags:
    if (p->actionPhase == RATATOSK_ATTACK_SHADOW_PUPPETEER) {
        Player_ClearScriptToggle();
        Ratatosk_SetFlags(p, 8);
        p->flags |= 16;
    }
    Ratatosk_SetFlags(p, 0x100000);
    if (p->actionPhase != RATATOSK_ATTACK_SHADOW_PUPPETEER)
        p->flags |= 64;
    Ratatosk_SetFlags(p, 0x1000000);
    Callback_InvokeActor(p, p->actionTryUpdate);
}

#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

// confidence=low: prioritizes defeat, recovery, and interrupted charge reactions.
void Hresvelgr_PlayDefeatSequence(void *);
void Hresvelgr_UpdateFlinch(void *);
void Hresvelgr_UpdateTimedPose(void *);
void Hresvelgr_UpdateMotionPhase(void *);

s32 Hresvelgr_TryStartReaction(struct HresvelgrTravelActor *p)
{
    struct HresvelgrTravelActor *q = p;
    if (p->base.health <= 0 && p->base.vulnerable) {
        Hresvelgr_SetFlags(p, 2);
        Hresvelgr_SetActionAnimation(p, HRESVELGR_MOVE_DEFEAT);
    }
    p->base.vulnerable = 0;
    if (Hresvelgr_TestFlags(p, 2)) {
        Hresvelgr_StartAction(p, 1, 0, 5);
        Hresvelgr_StartReaction(p, Hresvelgr_PlayDefeatSequence, 38);
        return 1;
    }
    if (p->base.actionFlags & 1) {
        q->savedPhase = p->base.actionPhase;
        Hresvelgr_StartAction(p, 1, 0, 0);
        Hresvelgr_StartReaction(p, Hresvelgr_UpdateFlinch, 34);
        return 1;
    }
    if (p->base.actionFlags & 0x10000000) {
        q->savedPhase = p->base.actionPhase;
        Hresvelgr_StartAction(p, 1, 0, 1);
        Hresvelgr_StartReaction(p, Hresvelgr_UpdateTimedPose, 35);
        return 1;
    }
    if (p->base.actionFlags & 0x100000) {
        q->savedPhase = p->base.actionPhase;
        q->savedCallback = p->base.actionCallback;
        q->savedAnimation = p->base.actionState;
        Hresvelgr_StartAction(p, 1, 0, 2);
        Hresvelgr_StartReaction(p, Hresvelgr_UpdateMotionPhase, 32);
        return 1;
    }
    return 0;
}

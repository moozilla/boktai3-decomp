#include "global.h"
void ActorAnimation_UpdateDirectional(void *);
void Sabata_UpdateRepeatedShot(void *);
void Sabata_UpdatePursuitSpin(void *, s32 elapsed);
void Sabata_UpdateLungeApproach(void *);
void Sabata_UpdateTimedAnimation(void *, s32 tick);
void Sabata_UpdateTimedResponse(void *, s32 tick);
void Sabata_UpdateSummonSpinSequence(void *);
void Sabata_UpdateDelayedFinish(void *);
void Sabata_UpdateImpactSlide(void *);
void ActorEffect_UpdateTimedSequence(void *);
void Sabata_UpdateHitJitter(void *);
void Sabata_UpdateKnockbackLanding(void *, s32 elapsed);
void Sabata_UpdateRemovalSequence(void *);
void Sabata_UpdateTurnToAlternateDirection(void *);
void Sabata_UpdateChargePaletteSequence(void *);
void Sabata_UpdateSongStopTransition(void *);
static void *sSabataStateDispatch[] = {
    NULL,
    ActorAnimation_UpdateDirectional,
    Sabata_UpdateRepeatedShot,
    Sabata_UpdatePursuitSpin,
    Sabata_UpdateLungeApproach,
    Sabata_UpdateTimedAnimation,
    Sabata_UpdateTimedResponse,
    Sabata_UpdateSummonSpinSequence,
    Sabata_UpdateDelayedFinish,
    Sabata_UpdateImpactSlide,
    ActorEffect_UpdateTimedSequence,
    Sabata_UpdateHitJitter,
    Sabata_UpdateKnockbackLanding,
    Sabata_UpdateRemovalSequence,
    Sabata_UpdateTurnToAlternateDirection,
    Sabata_UpdateChargePaletteSequence,
    Sabata_UpdateSongStopTransition,
};
struct T {
    u8 p0[0x90];
    u32 w90;
    u8 p1[0xa2 - 0x94];
    u8 ba2;
    u8 p2;
    u32 wa4;
    u8 p3[0xaa - 0xa8];
    u8 baa;
    u8 bab;
    u8 p4[0xb1 - 0xac];
    u8 bb1;
    u8 p5[0x100 - 0xb2];
    void *w100;
};
u32 Sabata_InitStateDispatch(struct T *p)
{
    if ((u8)(p->baa - 1) > 0x10)
        return 0;
    {
        void *v = sSabataStateDispatch[p->baa];
        p->bab = p->baa;
        p->w100 = v;
        p->w90 = 0;
        p->bb1 = 1;
        p->ba2 = 0;
        p->wa4 = 0;
        return 1;
    }
}

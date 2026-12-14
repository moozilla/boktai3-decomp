#include "bosses/sabata/sabata.h"
void ActorAnimation_UpdateDirectional(void *);
void Sabata_UpdateLungeApproach(void *);
void Sabata_UpdateTimedAnimation(void *, s32 tick);
void Sabata_UpdateTimedResponse(void *, s32 tick);
void Sabata_UpdateSummonSpinSequence(void *);
void Sabata_UpdateDelayedFinish(void *);
void Sabata_UpdateHitJitter(void *);
void Sabata_UpdateRemovalSequence(void *);
void Sabata_UpdateTurnToAlternateDirection(void *);
void Sabata_UpdateChargePaletteSequence(void *);
void Sabata_UpdateSongStopTransition(void *);

/* The moves, indexed by enum SabataMove. */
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

/* The request hook, once a frame: start the move the controller asked for (actionAnimation).
 * 1 if one was started. The bound admits move 17, one past the table; nothing requests it. */
u32 Sabata_InitStateDispatch(struct Sabata *sabata)
{
    if ((u8)(sabata->base.actionAnimation - 1) > SABATA_MOVE_END_CHARGE)
        return 0;
    {
        void *update = sSabataStateDispatch[sabata->base.actionAnimation];
        sabata->base.actionState = sabata->base.actionAnimation;
        sabata->base.actionCallback = update;
        sabata->base.callbackFrame = 0;
        sabata->base.actionChanged = 1;
        sabata->base.reactionPhase = 0;
        sabata->base.reactionTimer = 0;
        return 1;
    }
}

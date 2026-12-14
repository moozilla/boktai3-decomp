#include "bosses/sabata/sabata.h"
void SabataMove_Stand(void *);
void SabataMove_Dash(void *);
void SabataMove_Emote(void *, s32 tick);
void SabataMove_Emote2(void *, s32 tick);
void SabataMove_Summon(void *);
void SabataMove_Frost(void *);
void SabataMove_Flinch(void *);
void SabataMove_Defeat(void *);
void SabataMove_Turn(void *);
void SabataMove_Charge(void *);
void SabataMove_EndCharge(void *);

/* The moves, indexed by enum SabataMove. */
static void *sSabataStateDispatch[] = {
    NULL,
    SabataMove_Stand,
    SabataMove_Shoot,
    SabataMove_Spin,
    SabataMove_Dash,
    SabataMove_Emote,
    SabataMove_Emote2,
    SabataMove_Summon,
    SabataMove_Frost,
    SabataMove_Stagger,
    SabataMove_Dazed,
    SabataMove_Flinch,
    SabataMove_Knockback,
    SabataMove_Defeat,
    SabataMove_Turn,
    SabataMove_Charge,
    SabataMove_EndCharge,
};

/* The request hook, once a frame: start the move the controller asked for (actionAnimation).
 * 1 if one was started. The bound admits move 17, one past the table; nothing requests it. */
u32 Sabata_StartRequestedMove(struct Sabata *sabata)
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

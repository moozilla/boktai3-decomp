#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "npc/story_character/state_actor.h"

void Ratatosk_UpdateHeldKnockback(struct StateActor *);
void Ratatosk_UpdateInactiveWait(struct Ratatosk *);
void Ratatosk_UpdateFlinch(struct Ratatosk *);
void Ratatosk_UpdateFlinchRecovery(struct Ratatosk *);
void Ratatosk_UpdateStatusEffect(struct Ratatosk *);
static void *sRatatoskInactiveStateHandlers[] = {
    Ratatosk_UpdateHeldKnockback,  Ratatosk_UpdateInactiveWait, Ratatosk_UpdateFlinch,
    Ratatosk_UpdateFlinchRecovery, Ratatosk_UpdateStatusEffect,
};

void Ratatosk_UpdateInactiveState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskInactiveStateHandlers[p->base.actionPhase]);
}

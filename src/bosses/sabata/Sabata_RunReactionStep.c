#include "global.h"
#include "bosses/sabata/sabata.h"
void SabataReaction_Flinch(void *);
void SabataReaction_Knockback(void *);
void SabataReaction_KnockbackRelocate(struct Sabata *actor);
void SabataReaction_Defeat(void *);
static void *sSabataVariantHandlers[] = {
    SabataReaction_Flinch,
    SabataReaction_Knockback,
    SabataReaction_KnockbackRelocate,
    SabataReaction_Defeat,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunReactionStep(struct Sabata *sabata)
{
    Callback_InvokeActor(sabata, sSabataVariantHandlers[sabata->base.actionPhase]);
}

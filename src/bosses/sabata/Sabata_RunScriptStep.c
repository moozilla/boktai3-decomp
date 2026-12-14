#include "global.h"
#include "bosses/sabata/sabata.h"
void SabataScript_Stage(void *);
void SabataScript_Turn(void *);
void SabataScript_Charge(void *);
void SabataScript_EndCharge(void *);
static void *sSabataSubtypeHandlers[] = {
    SabataScript_Stage,
    SabataScript_Turn,
    SabataScript_Charge,
    SabataScript_EndCharge,
};
s32 Callback_InvokeActor(void *, void *);
void Sabata_RunScriptStep(struct Sabata *sabata)
{
    Callback_InvokeActor(sabata, sSabataSubtypeHandlers[sabata->base.actionPhase]);
}

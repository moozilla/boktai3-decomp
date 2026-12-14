#include "bosses/sabata/sabata.h"
#include "engine/engine.h"

void Sabata_RunGuardedPhaseCallback(void *);
void Sabata_RunPhaseEntryCallback(void *);
void Sabata_RunPhaseExitCallback(void *);

/* The controller's modes, indexed by enum SabataControllerMode. */
static void *sSabataResetPhaseHandlers[] = {
    Sabata_RunGuardedPhaseCallback,
    Sabata_RunPhaseEntryCallback,
    Sabata_RunPhaseExitCallback,
};

/* The controller, once a frame: run the current mode's step. */
void Sabata_ResetAndRunPhaseCallback(struct Sabata *sabata)
{
    sabata->base.unkA1 = 0;
    Callback_InvokeActor(sabata, sSabataResetPhaseHandlers[sabata->base.actionMode]);
}

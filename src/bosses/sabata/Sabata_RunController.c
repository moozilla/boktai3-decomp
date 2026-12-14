#include "bosses/sabata/sabata.h"
#include "engine/engine.h"

void Sabata_RunAiMode(void *);
void Sabata_RunReactionMode(void *);
void Sabata_RunScriptMode(void *);

/* The controller's modes, indexed by enum SabataControllerMode. */
static void *sSabataResetPhaseHandlers[] = {
    Sabata_RunAiMode,
    Sabata_RunReactionMode,
    Sabata_RunScriptMode,
};

/* The controller, once a frame: run the current mode's step. */
void Sabata_RunController(struct Sabata *sabata)
{
    sabata->base.unkA1 = 0;
    Callback_InvokeActor(sabata, sSabataResetPhaseHandlers[sabata->base.actionMode]);
}

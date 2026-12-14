#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
void Sabata_UpdateFrame(struct Sabata *);
void Sabata_ResetAndRunPhaseCallback(struct Sabata *);
u32 Sabata_InitStateDispatch(struct Sabata *);
void Sabata_RunUnpausedStateCallback(struct Sabata *);
void Sabata_UpdatePresentation(struct Sabata *);

/* Sabata's task update: the frame bookkeeping, the controller, the request hook (start a
 * requested move), the running move, then the presentation. A pauseClass of 1 stops him whenever
 * the engine is paused at all; otherwise only pause bits 0-2 do. */
s32 SceneActor_UpdateUnlessPaused(struct Sabata *sabata)
{
    if (!gEnginePauseFlags || (sabata->pauseClass != 1 && !(gEnginePauseFlags & 7))) {
        Sabata_UpdateFrame(sabata);
        Sabata_ResetAndRunPhaseCallback(sabata);
        Sabata_InitStateDispatch(sabata);
        Sabata_RunUnpausedStateCallback(sabata);
        Sabata_UpdatePresentation(sabata);
    }
    return 0;
}

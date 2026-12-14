#include "global.h"
#include "player/player_slot_status.h"
#include "npc/story_character/state_actor.h"

void Sabata_SelectStep(void *);
static void *sSabataGuardedPhaseHandlers[] = {
    Sabata_SelectStep,
};
s32 Sabata_CheckDefeat(void *);
s32 Callback_InvokeActor(void *, void *);

void Sabata_RunAiMode(struct StateActor *p)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (Sabata_CheckDefeat(p) == 0)
            Callback_InvokeActor(p, sSabataGuardedPhaseHandlers[p->actionIndex]);
    }
}

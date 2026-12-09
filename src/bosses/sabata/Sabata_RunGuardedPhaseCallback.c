#include "global.h"
#include "player/player_slot_status.h"
#include "npc/story_character/state_actor.h"

void Sabata_SelectCombatAction(void *);
static void *sSabataGuardedPhaseHandlers[] = {
    Sabata_SelectCombatAction,
};
s32 SabataState_BeginDepletedState(void *);
s32 Callback_InvokeActor(void *, void *);

void Sabata_RunGuardedPhaseCallback(struct StateActor *p)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (SabataState_BeginDepletedState(p) == 0)
            Callback_InvokeActor(p, sSabataGuardedPhaseHandlers[p->actionIndex]);
    }
}

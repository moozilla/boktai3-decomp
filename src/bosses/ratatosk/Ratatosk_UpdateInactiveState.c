#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "npc/story_character/state_actor.h"

void Ratatosk_UpdateFlagWaitState18(struct StateActor *);
void Ratatosk_UpdateWaitTimer(struct Ratatosk *);
void Ratatosk_UpdateTimedState16(struct Ratatosk *);
void Ratatosk_UpdateRestartState17(struct Ratatosk *);
void SceneEffect_EnterAndRestart(struct Ratatosk *);
static void *sRatatoskInactiveStateHandlers[] = {
    Ratatosk_UpdateFlagWaitState18, Ratatosk_UpdateWaitTimer,    Ratatosk_UpdateTimedState16,
    Ratatosk_UpdateRestartState17,  SceneEffect_EnterAndRestart,
};
void Callback_InvokeActor(void *, void *);

void Ratatosk_UpdateInactiveState(struct Ratatosk *p)
{
    Callback_InvokeActor(p, sRatatoskInactiveStateHandlers[p->actionPhase]);
}

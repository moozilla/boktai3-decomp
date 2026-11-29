#include "bosses/hresvelgr/hresvelgr_travel.h"

extern const u32 gUnk_08611D44[];

void ActorAnimation_ResetSequence(struct HresvelgrTravelActor *actor)
{
    actor->sequence = 0;
    actor->sequenceStep = 0;
    Hresvelgr_StartAction(actor, 0, 0, gUnk_08611D44[actor->sequenceStep]);
    actor->savedPhase = 0;
}

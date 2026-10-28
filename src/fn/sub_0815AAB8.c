// COMPILER: old_agbcc
#include "global.h"
#include "ram.h"
/* ScriptActor_ResetCountersFromScript: zeroes three standalone globals (gPlayerEnergyBurstLatch, gUnk_02000528, gPlayerCueTimer) with no actor/script lookup; sits in the ScriptActor command cluster so  */
#define ScriptActor_ResetCountersFromScript sub_0815AAB8

extern u16 gUnk_02000528;

void sub_0815AAB8(void)
{
    gPlayerEnergyBurstLatch = 0;
    gUnk_02000528 = 0;
    gPlayerCueTimer = 0;
}

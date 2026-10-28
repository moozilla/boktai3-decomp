#include "global.h"
extern u16 gPlayerCount;
extern u16 gPlayerTraversalMode;
extern u16 gPlayerSavedValue536;
extern u16 gPlayerTraversalActive;
extern u16 gParticleEffectPendingCount;
extern u16 gPlayerEnergyBurstLatch;
extern u16 gPlayerCueActive;
extern u16 gPlayerCueTimer;
extern u32 gUnk_02000560[4];
extern u32 gUnk_02000580[4];
extern u16 gTrackedPlayerId[4];
extern u16 gPlayerScriptStatus[2];
extern u16 gForceThreshold, gForceMagnitude, gForceAngle, gPlayerActionSelectionStamp;
// MATCHING_CONCESSION: register-pinning
// confidence=low: clears the link-mode shared arrays and counters in the movement-state tail.
#define Player_ResetLinkState sub_08158C14
void Player_ResetLinkState(void)
{
    s32 i;
    u16 *firstCounter, *secondCounter, *thirdCounter, *fourthCounter;
    s32 pairAddress;
    s32 pairBase;
    u16 zero;
    *(u16 *)0x02000544 = 0;
    for (i = 0; i < 4; i++) {
        gUnk_02000580[i] = 0;
        gTrackedPlayerId[i] = 0;
        gUnk_02000560[i] = 0;
    }

    gPlayerTraversalMode = 0;
    gPlayerSavedValue536 = 0;
    gPlayerTraversalActive = 0;
    firstCounter = &gParticleEffectPendingCount;
    secondCounter = &gPlayerEnergyBurstLatch;
    thirdCounter = &gPlayerCueActive;
    fourthCounter = &gPlayerCueTimer;
    // Keep these addresses live together until the counter resets.
    asm("" : : "g"(firstCounter), "g"(secondCounter), "g"(thirdCounter), "g"(fourthCounter));
    *firstCounter = 0;
    *secondCounter = 0;
    *thirdCounter = 0;
    *fourthCounter = 0;
    pairBase = (s32)gPlayerScriptStatus;
    pairAddress = pairBase;
    zero = 0;
    pairAddress += 2;
    do {
        *((u16 *)pairAddress) = zero;
        pairAddress -= 2;
    } while (pairAddress >= pairBase);
    gForceThreshold = 0;
    gForceMagnitude = 0;
    gForceAngle = 0;
    gPlayerActionSelectionStamp = 0;
}

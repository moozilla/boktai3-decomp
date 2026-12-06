#include "global.h"
#include "gba/m4a_internal.h"
#include "engine/ram.h"
// Stops all 32 music players and clears the tracked song slots then reinitializes m4a

void Sound_ResetAllPlayers(void)
{
    s32 i;
    for (i = 0; i <= 31; i++) {
        m4aMPlayStop(gMPlayTable[i].info);
        gMusicSlotSongs[i] = 0;
    }
    m4aSoundInit();
}

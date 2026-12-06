#include "global.h"
#include "player/player.h"
// Returns true when current stat B (energy; see LinkPlayer_InitEnergy) is at least the amount

bool32 LinkPlayer_HasEnergyAtLeast(struct Player *p, s32 amount)
{
    if (p->currentStatB < amount)
        return FALSE;
    return TRUE;
}

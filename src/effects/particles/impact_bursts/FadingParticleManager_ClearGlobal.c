#include "global.h"
#include "engine/ram.h"
// Clears gFadingParticleManager; precedes the FadingParticleGroup/Manager functions

void FadingParticleManager_ClearGlobal(void)
{
    gFadingParticleManager = 0;
}

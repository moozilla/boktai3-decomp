#include "global.h"
#include "engine/engine.h"

s32 SunClock_GetMoonPhase(void);

s32 AreaEffect_GetInitialParticleMode(void)
{
    if ((gEngineFlags & 0x100) || SunClock_GetMoonPhase() != 4)
        return 0;
    return 1;
}

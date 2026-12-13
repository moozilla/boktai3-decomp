#include "global.h"
#include "effects/weather/weather_state.h"
#include "system/game_state/game_state.h"

s32 SunClock_GetPhase(void);

s32 Weather_GetStormVolume(struct WeatherState *weather)
{
    s32 volume;
    s32 phase;

    if (gGameState->reverseRainnotActive != 0)
        volume = weather->stormVolume;
    else
        volume = (weather->stormVolumeScale * weather->stormVolume) >> 6;
    phase = SunClock_GetPhase();
    if (phase == 4 || phase == 5 || phase == 0)
        volume >>= 1;
    return volume;
}

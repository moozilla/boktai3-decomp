#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"

u32 Weather_IsActive(void)
{
    if (gWeatherState && !gWeatherState->alternateScroll)
        return 1;
    return 0;
}

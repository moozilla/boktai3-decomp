#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"

int Weather_Start(void)
{
    struct WeatherState *weather = gWeatherState;

    if (!weather)
        return -1;
    Weather_EnterPhase(weather, 1);
    weather->enabled = 1;
}

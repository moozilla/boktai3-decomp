#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"

int Weather_Stop(void)
{
    struct WeatherState *weather = gWeatherState;

    if (!weather)
        return -1;
    switch (weather->phase) {
        case 1:
        case 2:
        case 3:
            Weather_EnterPhase(weather, 4);
            break;
    }
    weather->enabled = 0;
}

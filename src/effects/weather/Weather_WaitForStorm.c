#include "global.h"
#include "effects/weather/weather_state.h"

void Palette_SetBrightnessMode(int);

int Weather_WaitForStorm(struct WeatherState *weather)
{
    if (weather->entered) {
        weather->entered = 0;
        Palette_SetBrightnessMode(1);
    }
    if (weather->phaseTimer > 99) {
        Weather_EnterPhase(weather, 2);
        return 1;
    }
    weather->phaseTimer++;
    return 0;
}

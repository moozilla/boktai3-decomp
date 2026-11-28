#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"

void Weather_ClearEffects(struct WeatherState *);

u32 Weather_Destroy(struct WeatherState *weather)
{
    Weather_ClearEffects(weather);
    gWeatherState = NULL;
    return 0;
}

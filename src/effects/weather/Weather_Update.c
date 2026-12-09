#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"

s32 Weather_UpdateStormTrigger(struct WeatherState *);
int Weather_WaitForStorm(struct WeatherState *);
int Weather_StormOnset(struct WeatherState *);
int Weather_ActiveStorm(struct WeatherState *);
s32 Weather_StormEnd(struct WeatherState *);
static s32 (*sWeatherPhaseCallbacks[])(struct WeatherState *) = {
    Weather_UpdateStormTrigger, Weather_WaitForStorm, Weather_StormOnset,
    Weather_ActiveStorm,        Weather_StormEnd,
};

void Weather_UpdateTilemapScroll(struct WeatherState *);
void WeatherParticles_Update(struct WeatherState *);

s32 Weather_Update(struct WeatherState *weather)
{
    s32 (*update)(struct WeatherState *) = sWeatherPhaseCallbacks[weather->phase];

    if (update)
        update(weather);
    if (weather->phase > 1)
        Weather_UpdateTilemapScroll(weather);
    if (weather->phase == 3) {
        s16 *timer = &gGameState->unk87A;

        *timer = 0x7FFF;
        gStormActive = 1;
    } else {
        s16 *timer = &gGameState->unk87A;

        if (*timer > 0)
            (*timer)--;
        gStormActive = 0;
    }
    if (gWeatherCollisionTimer > 0)
        gWeatherCollisionTimer--;
    WeatherParticles_Update(weather);
    weather->frame++;
    return 0;
}

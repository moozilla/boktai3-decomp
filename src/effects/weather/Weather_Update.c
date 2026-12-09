#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/ram.h"
#include "system/game_state/game_state.h"

extern s32 (*const Weather_PhaseCallbacks[])(struct WeatherState *);

void Weather_UpdateTilemapScroll(struct WeatherState *);
void WeatherParticles_Update(struct WeatherState *);

s32 Weather_Update(struct WeatherState *weather)
{
    s32 (*update)(struct WeatherState *) = Weather_PhaseCallbacks[weather->phase];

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

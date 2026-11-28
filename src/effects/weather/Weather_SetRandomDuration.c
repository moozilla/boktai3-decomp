#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"

s32 Mod(s32, s32);

void Weather_SetRandomDuration(struct WeatherState *weather)
{
    weather->thunderCountdown = weather->thunderInterval;
    if (weather->thunderIntervalRange != 0) {
        gRandomIndex = (gRandomIndex + 1) & 0x3FF;
        weather->thunderCountdown +=
            Mod(*(gRandomIndex + gRandomTable), weather->thunderIntervalRange);
    }
    if (weather->thunderCountdown < 10)
        weather->thunderCountdown = 10;
}

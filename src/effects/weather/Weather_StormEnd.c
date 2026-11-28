#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/video/render.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "system/game_state/game_state.h"

void Palette_SetBrightnessMode(s32);
void Script_Call(void *, s32);
s32 Weather_SpawnTerrainParticles(struct WeatherState *, s32, s32, s32);
s32 Mod(s32, s32);

static inline void Weather_ClearStormFlag(void)
{
    u32 *flags = &gGameState->flags868;
    u32 mask = ~0x1000;
    *flags &= mask;
}

s32 Weather_StormEnd(struct WeatherState *weather)
{
    if (weather->entered) {
        weather->entered = 0;
        Palette_SetBrightnessMode(3);
        Weather_ClearStormFlag();
        if (weather->onStormEnd)
            Script_Call(weather->onStormEnd, 0);
    }
    Bg_EnableDisplay(DISPCNT_BG1_ON);
    if (weather->phaseTimer <= 9 && !(weather->phaseTimer & 1))
        Bg_DisableDisplay(DISPCNT_BG1_ON);
    if (weather->phaseTimer <= 7)
        Weather_SpawnTerrainParticles(weather, 3, 10, 10);
    if (weather->phaseTimer > 29) {
        Weather_EnterPhase(weather, 0);
        Bg_DisableDisplay(DISPCNT_BG1_ON);
        gGameState->counters628[2] = gWeatherCooldownBase;
        if (gWeatherCooldownRange > 0) {
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            gGameState->counters628[2] +=
                Mod(*(gRandomIndex + gRandomTable), gWeatherCooldownRange);
        }
        return 1;
    }
    weather->tilemapLayer = 0;
    weather->phaseTimer++;
    return 0;
}

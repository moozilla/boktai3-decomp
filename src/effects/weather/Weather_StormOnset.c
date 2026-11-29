#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "gba/io_reg.h"
#include "system/game_state/game_state_flags.h"
void Script_Call(void *, int);
int Weather_SpawnTerrainParticles(struct WeatherState *, int, int, int);
int Weather_StormOnset(struct WeatherState *weather)
{
    if (weather->entered) {
        weather->entered = 0;
        GameState_SetWorldFlags(0x1000);
        if (weather->onStormStart)
            Script_Call(weather->onStormStart, 0);
    }
    Bg_EnableDisplay(DISPCNT_BG1_ON);
    if (weather->phaseTimer <= 14) {
        if ((weather->phaseTimer & 3) <= 2)
            Bg_DisableDisplay(DISPCNT_BG1_ON);
    } else if (weather->phaseTimer <= 29) {
        if ((weather->phaseTimer & 3) <= 1)
            Bg_DisableDisplay(DISPCNT_BG1_ON);
    } else {
        if (!(weather->phaseTimer & 3))
            Bg_DisableDisplay(DISPCNT_BG1_ON);
    }
    Weather_SpawnTerrainParticles(weather, 3, 10, 10);
    if (weather->phaseTimer > 44) {
        Weather_EnterPhase(weather, 3);
        return 1;
    }
    weather->tilemapLayer = 0;
    weather->phaseTimer++;
    return 0;
}

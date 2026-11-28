#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "system/clock/sun_clock.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/engine_pause.h"
#include "system/game_state/game_state_flags.h"
void Palette_SetBrightnessMode(int);
int Weather_TestFlags(int, int);
void Weather_SetRandomDuration(struct WeatherState *);
int Weather_SpawnTerrainParticles(struct WeatherState *, int, int, int);
int Mod(int, int);
void Sound_PlaySong(int);
void ScreenTransition_SendCommand(int, int, int, int, int, int, int);
int Weather_ActiveStorm(struct WeatherState *weather)
{
    if (weather->entered) {
        weather->entered = 0;
        if (!gStormTimer) {
            gStormTimer = weather->stormDuration;
            if (weather->stormDurationRange) {
                gRandomIndex = (gRandomIndex + 1) & 0x3FF;
                gStormTimer += Mod(*(gRandomIndex + gRandomTable), weather->stormDurationRange);
            }
        }
        weather->stormLight = 0;
        Bg_EnableDisplay(DISPCNT_BG1_ON);
        GameState_SetWorldFlags(0x1000);
        Palette_SetBrightnessMode(2);
    }
    if (!Weather_TestFlags(weather->flags, 8)) {
        if (!weather->thunderCountdown) {
            if (!(gEngineFlags & 1024) && gWeatherCollisionTimer > 0) {
                gGrayscaleControl = 5;
                Sound_PlaySong(103);
            }
            Weather_SetRandomDuration(weather);
        } else {
            if (gSunClock.phase > 2) {
                if (weather->thunderCountdown == 5)
                    ScreenTransition_SendCommand(0, 2, 31, 31, 31, 8191, 0);
                else if (weather->thunderCountdown == 3)
                    gWeatherCollisionTimer = 6;
            }
            weather->thunderCountdown--;
        }
    }
    if (!Weather_TestFlags(weather->flags, 1) && weather->phaseTimer > 29) {
        {
            s32 light = gGameState->unk876;

            light += weather->stormLight;
            weather->stormLight = light;
        }
        if (weather->stormLight > 59 || Engine_PauseBits(0x400)) {
            gStormTimer = 0;
            Weather_EnterPhase(weather, 4);
            return 1;
        }
    }
    if (!Weather_TestFlags(weather->flags, 2)) {
        if (gStormTimer <= 0) {
            Weather_EnterPhase(weather, 4);
            gStormTimer = 0;
            return 1;
        }
        gStormTimer--;
    }
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    Weather_SpawnTerrainParticles(weather, (*(gRandomIndex + gRandomTable) & 3) + 4, 1, 0);
    weather->tilemapLayer = 1 - weather->tilemapLayer;
    weather->phaseTimer++;
    return 0;
}

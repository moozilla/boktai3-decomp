#include "global.h"
#include "effects/weather/weather_state.h"
#include "effects/screen/background_controller.h"
#include "system/solar/solar_level.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/math/monster_particle_random.h"

s32 Script_GetKeywordValue(s32, s32);
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
s32 Mod(s32, s32);
void Weather_SetRandomDuration(struct WeatherState *);
s32 Weather_GetStormVolume(struct WeatherState *);
void Weather_InitParticles(struct WeatherState *);

s32 Weather_Initialize(struct WeatherState *weather)
{
    u8 *tilemap;
    void *map;
    s32 phase;
    s32 light;
    s32 *cooldown;

    gWeatherState = weather;
    if ((weather->alternateScroll = Script_GetKeywordValue('s', 0)) != 0)
        tilemap = BgGfx_LoadMapCached(0xB7D3);
    else
        tilemap = BgGfx_LoadMapCached(0xEA77);
    weather->tilemap = tilemap;
    map = Video_GetBackgroundMap(1);
    weather->scrollX[0] = 0;
    weather->scrollY[0] = 0;
    weather->scrollX[1] = 0;
    weather->scrollY[1] = 0;
    weather->tilemapLayer = 0;
    if (tilemap[0] == 'M' && tilemap[1] == 'P') {
        s32 offset = 0;

        Bg_SetPriority(1, 1);
        Bg_SetupLayers(3, 1, tilemap, 0, 0, 1, &offset);
    } else {
        Bg_SetupLayer(1, 1, tilemap, 0, 0, 0, 1, map);
    }
    if (Script_SeekToKeyword('r')) {
        weather->stormVolumeScale = Script_GetValue();
        weather->stormVolume = Script_GetValue();
    } else {
        weather->stormVolumeScale = 0x40;
        weather->stormVolume = 0x40;
    }
    if (Script_SeekToKeyword('i')) {
        weather->stormDuration = Script_GetValue();
        weather->stormDurationRange = Script_GetValue();
    } else {
        weather->stormDuration = 7200;
        weather->stormDurationRange = 3600;
    }
    if (gStormTimer > weather->stormDuration) {
        gStormTimer = weather->stormDuration;
        if (weather->stormDurationRange) {
            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            gStormTimer += Mod(*(gRandomIndex + gRandomTable), weather->stormDurationRange);
        }
    }
    if (Script_SeekToKeyword('c'))
        gGameState->counters628[2] = Script_GetValue();
    if (Script_SeekToKeyword('t')) {
        weather->thunderInterval = Script_GetValue();
        weather->thunderIntervalRange = Script_GetValue();
    } else {
        weather->thunderInterval = 300;
        weather->thunderIntervalRange = 300;
    }
    Weather_SetRandomDuration(weather);
    weather->enabled = Script_GetKeywordValue('a', 1);
    light = Solar_ReadLevel();
    cooldown = &gGameState->counters628[2];
    *cooldown += light >> 2;
    cooldown = &gGameState->counters628[2];
    if (*cooldown >= gWeatherCooldownBase)
        *cooldown = gWeatherCooldownBase;
    phase = 0;
    if (Solar_ReadLevel() == 0) {
        if (gStormTimer > 0) {
            if (gStormTimer < 100)
                gStormTimer = 100;
            phase = 3;
        } else if (gGameState->counters628[2] == 0) {
            s32 volume = Weather_GetStormVolume(weather);

            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            if (*(gRandomIndex + gRandomTable) % 64 < volume)
                phase = 3;
        }
    }
    Weather_EnterPhase(weather, Script_GetKeywordValue('m', phase));
    weather->flags = 0;
    if (Script_GetKeywordValue('N', 0))
        weather->flags |= 1;
    if (Script_GetKeywordValue('L', 0))
        weather->flags |= 2;
    if (Script_GetKeywordValue('R', 0))
        weather->flags |= 4;
    if (Script_GetKeywordValue('T', 0))
        weather->flags |= 8;
    if (weather->alternateScroll)
        weather->flags |= 0xC;
    weather->onStormStart = (void *)Script_GetKeywordValue('C', 0);
    weather->onStormEnd = (void *)Script_GetKeywordValue('O', 0);
    weather->driftTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 127) + 128;
    weather->drift = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) - 2;
    weather->targetDrift = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) - 2;
    Weather_InitParticles(weather);
    return 0;
}

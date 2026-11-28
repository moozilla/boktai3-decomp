#include "global.h"
#include "effects/weather/weather_state.h"
#include "effects/screen/background_controller.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/math/monster_particle_random.h"

s32 Script_GetKeywordValue(s32, s32);
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
s32 Mod(s32, s32);
void Weather_SetRandomDuration(struct WeatherState *);
s32 Weather_GetStormVolume(struct WeatherState *);
void sub_08017684(struct WeatherState *);

s32 Weather_Initialize(struct WeatherState *weather)
{
    u8 *tilemap;
    void *map;
    s32 phase;

    gWeatherState = weather;
    if ((weather->alternateScroll = Script_GetKeywordValue(0x73, 0)) != 0)
        tilemap = sub_08216E54(0xB7D3);
    else
        tilemap = sub_08216E54(0xEA77);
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
    if (Script_SeekToKeyword(0x72)) {
        weather->stormVolumeScale = Script_GetValue();
        weather->stormVolume = Script_GetValue();
    } else {
        weather->stormVolumeScale = 0x40;
        weather->stormVolume = 0x40;
    }
    if (Script_SeekToKeyword(0x69)) {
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
    if (Script_SeekToKeyword(0x63))
        gGameState->counters628[2] = Script_GetValue();
    if (Script_SeekToKeyword(0x74)) {
        weather->thunderInterval = Script_GetValue();
        weather->thunderIntervalRange = Script_GetValue();
    } else {
        weather->thunderInterval = 300;
        weather->thunderIntervalRange = 300;
    }
    Weather_SetRandomDuration(weather);
    weather->enabled = Script_GetKeywordValue(0x61, 1);
    {
        // One offset variable walks unk876 then counters628[2]: reassigned, it holds no
        // constant cse could hand to the later unk876 read, which reloads 0x876 as in the ROM.
        u8 *base = (u8 *)gGameState;
        u32 offset = 0x876;
        s32 storm = *(s16 *)(base + offset);
        offset = 0x630;
        *(s32 *)(base + offset) += storm >> 2;
    }
    if (gGameState->counters628[2] >= gWeatherCooldownBase)
        gGameState->counters628[2] = gWeatherCooldownBase;
    phase = 0;
    if (gGameState->unk876 == 0) {
        if (gStormTimer > 0) {
            if (gStormTimer <= 99)
                gStormTimer = 100;
            phase = 3;
        } else if (gGameState->counters628[2] == 0) {
            s32 volume = Weather_GetStormVolume(weather);

            gRandomIndex = (gRandomIndex + 1) & 0x3FF;
            if (*(gRandomIndex + gRandomTable) % 64 < volume)
                phase = 3;
        }
    }
    Weather_EnterPhase(weather, Script_GetKeywordValue(0x6D, phase));
    weather->flags = 0;
    if (Script_GetKeywordValue(0x4E, 0))
        weather->flags |= 1;
    if (Script_GetKeywordValue(0x4C, 0))
        weather->flags |= 2;
    if (Script_GetKeywordValue(0x52, 0))
        weather->flags |= 4;
    if (Script_GetKeywordValue(0x54, 0))
        weather->flags |= 8;
    if (weather->alternateScroll)
        weather->flags |= 0xC;
    weather->onStormStart = (void *)Script_GetKeywordValue(0x43, 0);
    weather->onStormEnd = (void *)Script_GetKeywordValue(0x4F, 0);
    weather->driftTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 127) + 128;
    weather->drift = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) - 2;
    weather->targetDrift = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) - 2;
    sub_08017684(weather);
    return 0;
}

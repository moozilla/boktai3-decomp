#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/math/monster_particle_random.h"
#include "engine/engine_pause.h"
#include "gba/io_reg.h"
#include "system/game_state/game_state_flags.h"
// confidence=low: checks light, cooldown, and random volume before entering storm phase one.
void Palette_SetBrightnessMode(s32);
u32 Weather_TestFlags(u32, u32);
s32 Weather_GetStormVolume(struct WeatherState *);
s32 Mod(s32, s32);

static inline void Weather_ClearStormFlag(void)
{
    u32 *flags = &gGameState->flags868;
    u32 mask = ~0x1000;
    *flags &= mask;
}

static inline s32 *Weather_CooldownTimer(void)
{
    return &gGameState->counters628[2];
}

s32 Weather_UpdateStormTrigger(struct WeatherState *weather)
{
    if (weather->entered) {
        weather->entered = 0;
        Weather_ClearStormFlag();
        Palette_SetBrightnessMode(0);
        Bg_DisableDisplay(DISPCNT_BG1_ON);
    }
    if (!Weather_TestFlags(weather->flags, 2)) {
        s32 volume = Weather_GetStormVolume(weather);
        s32 light = gGameState->unk876;

        if (!Engine_PauseBits(0x400) && weather->enabled) {
            if (light > 0) {
                s32 *cooldown = Weather_CooldownTimer();

                *cooldown += light >> 2;
                cooldown = Weather_CooldownTimer();
                if (*cooldown >= gWeatherCooldownBase)
                    *cooldown = gWeatherCooldownBase;
            } else {
                s32 *cooldown = Weather_CooldownTimer();

                if (*cooldown == 0) {
                    if ((s32)(ParticleRandom_ReadSample(gRandomTable) & 63) < volume)
                        goto beginStorm;
                    *cooldown = gWeatherCooldownBase;
                    if (gWeatherCooldownRange > 0) {
                        s32 extra =
                            Mod(ParticleRandom_ReadSample(gRandomTable), gWeatherCooldownRange);

                        *Weather_CooldownTimer() += extra;
                    }
                } else {
                    (*cooldown)--;
                }
            }
        }
    }
    goto done;
beginStorm:
    Weather_EnterPhase(weather, 1);
    return 1;
done:
    weather->phaseTimer++;
    return 0;
}

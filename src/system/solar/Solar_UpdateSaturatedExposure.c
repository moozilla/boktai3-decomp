#include "global.h"
#include "system/game_state/game_state.h"
#include "system/solar/solar_measurement_task.h"

/* In strong light extend the particle effect. In weak light let it fade
 * until the cooldown resets both the timer and the accumulated dose. */
void Solar_SaveExposureTimestamp(void);
u32 Solar_HasExposureCooldownElapsed(void);

static inline u8 Solar_IsBlocked(void)
{
    u32 m = 0x8400;
    if (gGameState->flags868 & m)
        return 1;
    return 0;
}

void Solar_UpdateSaturatedExposure(struct SolarMeasurementTask *obj)
{
    if (gGameState->solarExposure > 29999) {
        if (gGameState->sunLevel > 2 && !Solar_IsBlocked()) {
            s16 *rate;
            Solar_SaveExposureTimestamp();
            rate = &gGameState->playerParticleRate;
            if ((*rate += gGameState->sunLevel) > 5000)
                gGameState->playerParticleRate = 5000;
        } else {
            if (gGameState->playerParticleRate > 0)
                gGameState->playerParticleRate--;
            if (Solar_HasExposureCooldownElapsed()) {
                s32 *exposure = &gGameState->solarExposure;
                *exposure = 0;
                gGameState->playerParticleRate = 0;
            }
        }
    }
}

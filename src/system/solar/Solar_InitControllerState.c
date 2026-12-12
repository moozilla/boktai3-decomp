// COMPILER: old_agbcc
#include "global.h"
#include "engine/runtime.h"
#include "system/game_state/game_state.h"
#include "system/solar/solar_measurement_task.h"
void Solar_UpdateMeasurement(struct SolarMeasurementTask *);
void Solar_InitControllerState(struct SolarController *controller)
{
    s16 *intensity, *level;
    u8 *start = &controller->measurement.unk18;
    *start = 1;
    controller->mode = Solar_UpdateMeasurement;
    controller->measurement.state = 0;
    controller->measurement.count = 0;
    controller->measurement.debugRepeat = 0;
    intensity = &gGameState->sunIntensity;
    *intensity = gSolarSavedLevel;
    level = &gGameState->sunLevel;
    *level = gSolarSavedCachedLevel;
}

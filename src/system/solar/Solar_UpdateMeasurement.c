#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/runtime.h"
#include "system/solar/solar_measurement_task.h"
void Solar_StartMeasurement(void), Solar_UpdateExposureStats(struct SolarMeasurementTask *);
s32 Solar_GetIntensity(void), Solar_GetLevelForIntensity(s32), Solar_ApplyIntensityModifiers(s32);
void Solar_UpdateMeasurement(struct SolarMeasurementTask *obj)
{
    switch (obj->state) {
        case 0:
            if (++obj->count > 29) {
                Solar_StartMeasurement();
                obj->state = 1;
                obj->count = 0;
            }
            break;
        case 1:
            if (++obj->count > 59) {
                obj->state = 2;
                obj->count = 0;
            }
            break;
        case 2:
            obj->a = Solar_GetIntensity();
            obj->gain = Solar_GetLevelForIntensity(obj->a);
            GameState_WriteS16(&gGameState->sunIntensity, Solar_ApplyIntensityModifiers(obj->a));
            GameState_WriteS16(&gGameState->sunLevel,
                               Solar_GetLevelForIntensity(gGameState->sunIntensity));
            Solar_UpdateExposureStats(obj);
            gSolarSavedLevel = gGameState->sunIntensity;
            gSolarSavedCachedLevel = gGameState->sunLevel;
            break;
    }
}

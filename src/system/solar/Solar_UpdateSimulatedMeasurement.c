#include "global.h"
#include "system/game_state/game_state.h"
#include "engine/runtime.h"
#include "system/solar/solar_measurement_task.h"
// Measurement state callback variant that uses the debug simulated intensity instead of the sensor; mirrors Solar_UpdateMeasurement
void Solar_StartMeasurement(void), Solar_UpdateExposureStats(struct SolarMeasurementTask *);
u16 Solar_UpdateDebugIntensity(struct SolarMeasurementTask *);
s32 Solar_GetIntensity(void), Solar_GetLevelForIntensity(s32), Solar_ApplyIntensityModifiers(s32);
void Solar_UpdateSimulatedMeasurement(struct SolarMeasurementTask *obj)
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
            obj->a = Solar_UpdateDebugIntensity(obj);
            obj->gain = Solar_GetLevelForIntensity(obj->a);
            *(u16 *)&gGameState->unk874 = Solar_ApplyIntensityModifiers(obj->a);
            *(u16 *)&gGameState->unk876 = Solar_GetLevelForIntensity(gGameState->unk874);
            Solar_UpdateExposureStats(obj);
            gSolarSavedLevel = gGameState->unk874;
            gSolarSavedCachedLevel = gGameState->unk876;
            break;
    }
}

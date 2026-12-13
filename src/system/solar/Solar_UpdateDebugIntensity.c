#include "global.h"
#include "engine/engine.h"
#include "engine/runtime.h"
#include "engine/input.h"
#include "scene/areas/area_effect_link.h"
#include "system/solar/solar_measurement_task.h"
/* Debug input. With A held, L raises and R lowers simulated intensity (0..140).
 * In link mode this uses the local participant's pad and assumes a session exists. */

u16 Solar_UpdateDebugIntensity(struct SolarMeasurementTask *task)
{
    struct RuntimePadState *keys;
    if (gEngineFlags & 0x800)
        keys = &gPadState[LinkSession_GetLocalPlayer()];
    else
        keys = gPadState;
    if (keys->held & A_BUTTON) {
        if (keys->held & L_BUTTON) {
            if (!(++*(u16 *)&task->debugRepeat & 1) && gSolarSimulatedIntensity < 0x8c)
                gSolarSimulatedIntensity++;
        } else if (keys->held & R_BUTTON) {
            if (!(++*(u16 *)&task->debugRepeat & 1) && gSolarSimulatedIntensity != 0)
                gSolarSimulatedIntensity--;
        }
    }
    return gSolarSimulatedIntensity;
}

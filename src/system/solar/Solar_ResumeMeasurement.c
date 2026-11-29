#include "global.h"
#include "engine/runtime.h"
#include "engine/ram.h"
#include "system/solar/solar_measurement_task.h"
void Solar_StartMeasurement(void);
void Solar_ResumeMeasurement(void)
{
    if (gSolarController) {
        if (gSolarController->measurement.state != 0) {
            gSolarController->measurement.state = 1;
            gSolarController->measurement.count = 0;
            Solar_StartMeasurement();
        }
        gSolarPaused = 0;
    }
}

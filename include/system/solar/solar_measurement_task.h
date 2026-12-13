#ifndef GUARD_INCLUDE_SYSTEM_SOLAR_SOLAR_MEASUREMENT_TASK_H
#define GUARD_INCLUDE_SYSTEM_SOLAR_SOLAR_MEASUREMENT_TASK_H

#include "engine/runtime.h"

struct SolarMeasurementTask {
    struct RuntimeTask task;
    u8 unk18;
    u8 state;
    u16 pad1a; /* confidence=low */
    s16 a;
    u16 gain; /* confidence=low */
    u16 count;
    u16 debugRepeat; /* 0x22: paces the simulated intensity buttons */
    u16 frame;
    u16 idle;
    u16 frac;
    u8 pad2A[0x2];
};

typedef char SolarMeasurementTaskSizeCheck[sizeof(struct SolarMeasurementTask) == 0x2c ? 1 : -1];

/* The controller task behind gSolarController: measurement state and its per-frame mode. */
struct SolarController {
    struct SolarMeasurementTask measurement;
    void (*mode)(struct SolarMeasurementTask *); /* 0x2C */
};

typedef char SolarControllerSizeCheck[sizeof(struct SolarController) == 0x30 ? 1 : -1];

#endif

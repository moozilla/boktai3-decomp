#ifndef GUARD_COFFIN_BIKE_RECOIL_H
#define GUARD_COFFIN_BIKE_RECOIL_H

#include "global.h"

enum { COFFIN_BIKE_RECOIL_ACTIVE = 1 };

static inline u32 CoffinBike_DamageFlagsWithoutRecoil(const u8 *flags)
{
    u32 flagsRemaining = ~COFFIN_BIKE_RECOIL_ACTIVE;
    flagsRemaining &= *flags;
    return flagsRemaining;
}

#endif

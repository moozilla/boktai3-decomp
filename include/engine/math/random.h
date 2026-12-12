#ifndef GUARD_ENGINE_MATH_RANDOM_H
#define GUARD_ENGINE_MATH_RANDOM_H

#include "engine/engine_globals.h"
#include "engine/ewram_layout.h"

/* Random_InitValueTable seeds the index. Each draw advances before reading. */
static inline int Random_NextSample(void)
{
    const u16 *table = EWRAM_TABLES->randomTable;

    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return table[gRandomIndex];
}

#endif

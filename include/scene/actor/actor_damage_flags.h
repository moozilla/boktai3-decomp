#ifndef GUARD_ACTOR_DAMAGE_FLAGS_H
#define GUARD_ACTOR_DAMAGE_FLAGS_H

#include "global.h"

/* ActorStats_ApplyPendingDamage consumes this bit before resolving a hit. */
enum { ACTOR_DAMAGE_PENDING = 1 };

static inline u32 ActorDamageFlags_WithoutPending(const u8 *flags)
{
    u32 flagsRemaining = ~ACTOR_DAMAGE_PENDING;
    flagsRemaining &= *flags;
    return flagsRemaining;
}

#endif

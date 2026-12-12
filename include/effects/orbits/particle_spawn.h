#ifndef GUARD_EFFECTS_ORBITS_PARTICLE_SPAWN_H
#define GUARD_EFFECTS_ORBITS_PARTICLE_SPAWN_H

#include "scene/collision/contact_position.h"

s32 EffectManager_SpawnParticlesAt(s32 count, u32 type, u32 amount,
                                   const struct ContactPosition *position,
                                   const struct ContactPosition *positions, s32 timerBase,
                                   s32 timerRange);

#endif

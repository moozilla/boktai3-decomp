#ifndef GUARD_SPARK_PARTICLE_SPAWN_H
#define GUARD_SPARK_PARTICLE_SPAWN_H

#include "scene/collision/contact_position.h"

s32 SparkParticle_Spawn(const struct ContactPosition *position, u8 count,
                        const struct ContactPosition *spread, s32 angle, s32 speed,
                        s32 verticalRange, s32 kind, u32 priority);

#endif

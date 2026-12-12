#include "global.h"
#include "engine/engine.h"
#include "effects/particles/spark_particle_spawn.h"
#include "engine/math/random.h"

/* The first spray has one to four sparks, the second one or two.
 * Spawning can consume samples. Draw the next count after the first call. */
static inline void Centipede_SpawnSparkPair(const struct ContactPosition *position,
                                            const struct ContactPosition *spread, s32 firstAngle,
                                            s32 secondAngle)
{
    u32 count = (Random_NextSample() & 3) + 1;
    SparkParticle_Spawn(position, count, spread, firstAngle, 4, 20, 2, 1);
    count = (Random_NextSample() & 1) + 1;
    SparkParticle_Spawn(position, count, spread, secondAngle, 4, 20, 2, 1);
}

void Centipede_SpawnSparkBurst(struct ContactPosition *position)
{
    struct ContactPosition spread;

    spread.x = 80;
    spread.y = 60;
    spread.z = 60;

    Centipede_SpawnSparkPair(position, &spread, 0x20, 0x40);
    Centipede_SpawnSparkPair(position, &spread, 0x5E, 0x80);
    Centipede_SpawnSparkPair(position, &spread, 0xC4, 0xF0);
    Sound_PlaySong(0xE5);
}

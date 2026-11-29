#include "effects/particles/spark_particle.h"
/* SparkParticle_CreateFromScript: Parses particle count and position plus optional spread and motion settings from script keywords and calls the particle creator */
union SparkParticleVector {
    struct ContactPackedVector packed;
    struct ContactPosition position;
};
static inline void ClearVector(void *destination, u32 *zero)
{
    *zero = 0;
    CpuSet(zero, destination, 0x05000002);
}
void SparkParticle_CreateFromScript(void)
{
    u8 zero[4];
    union SparkParticleVector position, spread;
    const struct ContactPosition *spreadArg;
    s32 angle, speed, kind, priority;
    u8 count = Script_GetKeywordValue('n', 0);

    if (count && Script_SeekToKeyword('p')) {
        position.packed.x = Script_GetValue();
        position.packed.y = Script_GetValue();
        position.packed.z = Script_GetValue();
        if (Script_SeekToKeyword('o')) {
            spread.packed.x = Script_GetValue();
            spread.packed.y = Script_GetValue();
            spread.packed.z = Script_GetValue();
            spreadArg = &spread.position;
        } else {
            ClearVector(&spread, (u32 *)zero);
            spreadArg = &spread.position;
        }
        angle = Script_GetKeywordValue('d', 0);
        speed = Script_GetKeywordValue('s', 0);
        kind = Script_GetKeywordValue('k', 1);
        priority = Script_GetKeywordValue('r', 2);
        SparkParticle_Spawn(&position.position, count, spreadArg, angle, speed, 0, kind, priority);
    }
}

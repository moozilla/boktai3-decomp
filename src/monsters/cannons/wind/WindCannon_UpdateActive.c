#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "engine/math/scene_vec.h"

struct FanCannon {
    s32 age;
    u8 unk_04[0x28];
    struct ContactPosition position;
    u8 unk_34[0x108 - 0x34];
    s32 range;
    s16 maximumWind;
    u8 unk_10E[0x11A - 0x10E];
    s8 direction;
    u8 reverse;
    s16 period, palette, wind;
};
struct ParticleParameters {
    u32 data[14];
};
extern s16 gSineTable[];
s32 Mod(s32, s32);
void EnemyAttackParticle_InitParameters(void *);
void EnemyAttackParticle_SetGraphicsParameters(void *, u32, u32, s32);
void EnemyAttackParticle_SetMotionParameters(void *, u16, u16, u8, u32);
void EnemyAttackParticle_AddFlags(void *, u32);
s32 EnemyAttackParticle_Emit(void *, void *);

/* The same origin is used for the jitter and the particle-frame draw. */
static inline u32 WindCannon_SampleOrigin(void)
{
    return (u32)gRandomTable + (PARTICLE_RANDOM_SAMPLE_ORIGIN - RANDOM_TABLE_ADDR);
}

static inline s32 WindCannon_RandomRange(s32 range, const u16 *samples)
{
    s32 result = 0;
    if (range)
        result = Mod(ParticleRandom_ReadDirectSample(samples), range);
    return result;
}

static inline s32 WindCannon_Scale(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

static inline void WindCannon_Polar(struct ContactPosition *out, u8 angle, s32 radius)
{
    s16 cosine, sine;
    cosine = gSineTable[(angle + 64) & 255];
    out->x = WindCannon_Scale(radius * cosine);
    out->y = 0;
    sine = gSineTable[angle];
    out->z = WindCannon_Scale(sine * radius);
}

static inline void WindCannon_AddPosition(struct ContactPosition *out,
                                          const struct ContactPosition *a,
                                          const struct ContactPosition *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

u32 WindCannon_UpdateActive(struct FanCannon *p)
{
    struct ParticleParameters parameters;
    struct ContactPosition position, velocity, offset;
    struct ContactPosition *pos;
    u8 baseAngle;
    u8 angle;
    s32 frame, distance, half, span;
    const void *source;
    if (Mod(p->age, 30) == 0) {
        position = p->position;
        pos = &position;
        if (p->direction == 0) {
            s16 sample;
            s32 value;
            baseAngle = 0;
            sample = ParticleRandom_ReadRelativeSample(WindCannon_SampleOrigin(),
                                                       (const u16 *)RANDOM_TABLE_ADDR);
            value = (u16)pos->z - 128;
            pos->z = ((u8)sample) + value;
            pos->y += 128;
            if (!p->reverse)
                angle = 128;
            else
                angle = 0;
        } else {
            s16 sample;
            s32 value;
            baseAngle = 64;
            sample = ParticleRandom_ReadRelativeSample(WindCannon_SampleOrigin(),
                                                       (const u16 *)RANDOM_TABLE_ADDR);
            value = (u16)pos->x - 128;
            pos->x = ((u8)sample) + value;
            pos->y += 128;
            if (!p->reverse)
                angle = 192;
            else
                angle = 64;
        }
        WindCannon_Polar(&velocity, angle, p->wind);
        velocity.y = 0;
        source = (const u16 *)RANDOM_TABLE_ADDR;
        frame = ParticleRandom_ReadRelativeSample(WindCannon_SampleOrigin(), source) & 3;
        if (frame == 3)
            frame = 2;
        frame += 17;
        if (!p->reverse) {
            half = p->range >> 1;
            span = p->range - half;
            distance = half;
            if (span)
                distance += Mod(ParticleRandom_ReadDirectSample(source), span);
            WindCannon_Polar(&offset, baseAngle, distance);
        } else {
            s32 radius = WindCannon_RandomRange(p->range >> 1, source);
            struct ContactPosition *out = &offset;
            distance = radius;
            WindCannon_Polar(out, baseAngle, distance);
        }
        source = &offset;
        WindCannon_AddPosition(&position, &position, source);
        EnemyAttackParticle_InitParameters(&parameters);
        EnemyAttackParticle_SetGraphicsParameters(&parameters, 0x7e7c, frame, 0x1bf);
        EnemyAttackParticle_SetMotionParameters(&parameters, 0, 30, angle, p->maximumWind);
        source = gRandomTable;
        if (ParticleRandom_ReadDirectSample(source) & 1)
            EnemyAttackParticle_AddFlags(&parameters, 4);
        if (ParticleRandom_ReadDirectSample(source) & 1)
            EnemyAttackParticle_AddFlags(&parameters, 8);
        EnemyAttackParticle_Emit(&parameters, &position);
    }
    p->wind++;
    if (p->wind > p->maximumWind)
        p->wind = p->maximumWind;
}

#include "global.h"
#include "engine/engine.h"
#include "engine/math/math_shift.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "effects/healing/flicker_particle_layout.h"

struct FlickerParticlePool {
    u8 unk_00[0x7C];
    u16 x, y;
    u8 unk_80[0x168 - 0x80];
    struct FlickerParticle particles[8];
};
extern s16 gSineTable[];
void FlickerParticle_UpdateSecondaryMotion(struct FlickerParticle *);

void FlickerParticle_StartSecondaryBurst(struct FlickerParticlePool *s)
{
    s32 i = 0;
    u32 *randomIndex;
    struct FlickerParticlePool *cursor;
    s32 randomMask;
    const s16 *sine;
    u32 offset;
    const u16 *table;

    randomIndex = &gRandomIndex;
    randomMask = sizeof(gRandomTable) / sizeof(gRandomTable[0]) - 1;
    sine = gSineTable;
    cursor = s;
    offset = 0;
    table = gRandomTable;
    for (; i < 8; i++) {
        s32 angle;
        s32 radius;
        s32 sample;
        s16 amplitude;
        s16 phase;
        cursor->particles[0].x = s->x + 8;
        cursor->particles[0].y = s->y + 8;
        angle = i * 32 +
                (((s32)ParticleRandom_NextSample(table, randomIndex, randomMask) >> 3) & 15) - 8;
        sample = ParticleRandom_NextSample(table, randomIndex, randomMask);
        radius = ((s16)(sample >> 3) & 3) + 4;
        phase = (angle + 64) & 255;
        amplitude = sine[phase];
        cursor->particles[0].velocityX = Math_ShiftTowardZero(amplitude * radius, 12);
        phase = angle & 255;
        amplitude = sine[phase];
        cursor->particles[0].velocityY = Math_ShiftTowardZero(amplitude * radius, 12);
        {
            u8 *base = (u8 *)s->particles;
            struct FlickerParticle *particle;
            particle = (struct FlickerParticle *)(base + offset);
            particle->flags &= ~1;
        }
        cursor->particles[0].active = 1;
        cursor->particles[0].age = 0;
        {
            u8 *base = (u8 *)&s->particles[0].callback;
            *(void (**)(struct FlickerParticle *))(base + offset) =
                FlickerParticle_UpdateSecondaryMotion;
        }
        cursor = (struct FlickerParticlePool *)((u8 *)cursor + sizeof(struct FlickerParticle));
        offset += sizeof(struct FlickerParticle);
    }
}

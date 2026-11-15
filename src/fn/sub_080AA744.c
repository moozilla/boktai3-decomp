#include "global.h"
// MATCHING_CONCESSION: register-pinning
#include "engine.h"
#include "ram.h"

extern const s16 gUnk_086149C4[];

struct TrailVector {
    s16 x, y, z, pad;
};

struct TrailSegment {
    u8 unknown0[0x105];
    u8 flags;
    u8 unknown106[0x16];
    struct TrailVector velocity;
    u8 unknown124[4];
};

struct TentacleTrail {
    u8 unknown0[0x3D4];
    struct TrailSegment segments[4];
    u8 unknown874[0x5C];
    u16 soundFlags;
    u8 unknown8D2[8];
    s16 segmentCount;
};

struct TentacleActor {
    u8 unknown0[0x2EC];
    s16 velocity[3];
    u8 unknown2F2[0x3D0 - 0x2F2];
    struct TentacleTrail *trail;
};

static inline u8 TrailTestSegment(struct TrailSegment *seg, u32 mask)
{
    u32 value = seg->flags;
    if (mask & value)
        return 1;
    return 0;
}

static inline s32 TrailScale12(s32 product)
{
    if (product >= 0)
        return product >> 12;
    return -((-product) >> 12);
}

static inline u32 TrailSampleRandom(u32 *cursor)
{
    u32 offset;
    *cursor = (*cursor + 1) & 1023;
    offset = *cursor * 2;
    return *(const u16 *)(offset + (u32)gRandomTable);
}

static inline s16 TrailSine(s32 angle)
{
    return gUnk_086149C4[angle & 0xFF];
}

static inline void TrailSetPolarVelocity(struct TrailVector *velocity, s32 angle, s32 magnitude)
{
    register s32 speed asm("r5") = magnitude;
    velocity->x = TrailScale12(TrailSine(angle + 0x40) * speed);
    velocity->y = 0;
    velocity->z = TrailScale12(TrailSine(angle) * speed);
}

static inline s32 TrailSpeedSquared(s16 *v)
{
    s32 sum = v[0] * v[0];
    sum += v[1] * v[1];
    sum += v[2] * v[2];
    return sum;
}

static inline u8 TrailHasSound(struct TentacleTrail *trail)
{
    u32 mask = 4;
    if (trail->soundFlags & mask)
        return 1;
    return 0;
}

static inline void TrailClearFlags(struct TentacleTrail *trail, u32 mask)
{
    trail->soundFlags &= ~mask;
}

/* Apply a random horizontal impulse to each active, visible segment. */
void sub_080AA744(struct TentacleActor *actor)
{
    struct TentacleTrail *trail = actor->trail;
    s32 i;
    s32 mask = TrailSpeedSquared(actor->velocity);

    if (mask > 0x400)
        mask = 0xFF;
    else if (mask > 0x80)
        mask = 0x7F;
    else
        mask = 0x3F;

    for (i = 0; i < trail->segmentCount; i++) {
        if (TrailTestSegment(&trail->segments[i], 2) && !TrailTestSegment(&trail->segments[i], 1)) {
            u32 r = TrailSampleRandom(&gRandomIndex);
            TrailSetPolarVelocity(&trail->segments[i].velocity, r & mask, 12);
        }
    }

    if (TrailHasSound(trail)) {
        Sound_PlaySong(0x3D4);
        TrailClearFlags(trail, 4);
    }
}

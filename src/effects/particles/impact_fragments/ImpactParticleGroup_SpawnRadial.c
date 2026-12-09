#include "global.h"
#include "engine/engine.h"
#include "effects/particles/particle_group.h"
#include "engine/ram.h"
// confidence=medium: fills a particle group with randomized polar velocities.
extern u32 gImpactParticleTiles[];
static inline int CellIndex(struct ContactPosition *p)
{
    int x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0xffff;
    return gTerrainMap->rows[z] + x;
}
struct ParticleGroupManager *ImpactParticleManager_Create(void *, u32);
s32 Mod(s32, s32);
void Effect_EnsureLinked(void *, s32);
static inline s32 Random(u16 *table, u32 mask, u32 *rng)
{
    u32 r = (*rng + 1) & mask;
    u16 sample;
    *rng = r;
    sample = table[r];
    return sample;
}
static inline s32 FixedMultiply(s32 a, s32 b)
{
    s32 value = a * b;
    if (value >= 0)
        return value >> 12;
    return -(-value >> 12);
}
static inline void Direction(struct ContactPosition *cursor, s32 baseDirection, s32 offset,
                             s32 speed)
{
    struct ContactPosition *out = cursor;
    s32 angle = baseDirection + offset;
    out->x = FixedMultiply(gSineTable[(angle + 64) & 255], speed);
    out->y = 0;
    out->z = FixedMultiply(gSineTable[angle & 255], speed);
}
static inline s32 ReadScalar(const s32 *value)
{
    return *value;
}
static inline struct ContactPosition *ReadOrigin(struct ContactPosition *const *value)
{
    return *value;
}
static inline s32 SpawnInline(s32 count, s32 options, struct ContactPosition *position, s32 angle,
                              s32 angleRange, s32 speed, s32 speedRange, s32 vertical,
                              s32 verticalRange, s32 lifetime, s32 lifetimeMask)
{
    struct ParticleGroupManager *manager = gParticleGroupManager;
    struct ParticleGroup *group;
    struct ParticleGroup *pool;
    u32 *seed;
    s32 priority;
    s32 j;
    s32 halfRange;
    s32 palette;
    s32 angleOffset;
    s32 i;
    struct ParticleGroupGraphics *resource;
    if (!manager) {
        manager = ImpactParticleManager_Create(0, 0);
        if (!manager)
            return -1;
    }
    halfRange = ReadScalar(&options);
    priority = halfRange >> 8;
    options &= 255;
    palette = 8;
    if (count > palette)
        count = palette;
    if (options <= 20) {
        resource = manager->small;
        palette = resource->paletteBank;
    } else {
        resource = manager->large;
        palette = resource->paletteBank + 1;
    }
    halfRange = angleRange >> 1;
    j = 0;
    seed = &gRandomIndex;
    pool = manager->groups;
    group = manager->groups;
    for (; j < 6; group++, pool++, j++) {
        if (!group->active) {
            group->active = 1;
            group->type = options;
            group->count = count;
            if (priority > 0)
                group->priority = priority - 1;
            else
                group->priority = 2;
            i = 0;
            angleOffset = count;
            if (i < angleOffset) {
                u32 randomMask = 0x3ff;
                u16 *table = gRandomTable;
                struct ContactPosition *vector = &pool->particles[0].velocity;
                struct ParticleGroupParticle *particle;
                u8 *sprite;
                s32 normalizedAngle;
                particle = pool->particles;
                sprite = (u8 *)&pool->particles[0].flags;
                normalizedAngle = ReadScalar(&angle);
                normalizedAngle &= 255;
                angleOffset = normalizedAngle * 2;
                i = count;
                do {
                    particle->active = 1;
                    particle->unknown1 = 1;
                    particle->timer = 0;
                    particle->lifetime =
                        lifetime + (Random(table, randomMask, seed) & lifetimeMask);
                    particle->cell = CellIndex(ReadOrigin(&position));
                    particle->height = position->y;
                    {
                        s32 magnitude;
                        if (speedRange) {
                            magnitude = speed + Mod(Random(table, randomMask, seed), speedRange);
                        } else
                            magnitude = speed;
                        if (angleRange) {
                            s32 offset = Mod(Random(table, randomMask, seed), angleRange);
                            s32 baseDirection = angle - halfRange;
                            Direction(vector, baseDirection, offset, magnitude);
                        } else {
                            struct ContactPosition *out = vector;
                            out->x = FixedMultiply(gSineTable[(angle + 64) & 255], magnitude);
                            out->y = 0;
                            out->z = FixedMultiply(*((s16 *)(((u8 *)gSineTable) + angleOffset)),
                                                   magnitude);
                        }
                    }
                    if (verticalRange) {
                        particle->velocity.y =
                            vertical + Mod(Random(table, randomMask, seed), verticalRange);
                    } else
                        particle->velocity.y = vertical;
                    if ((Random(table, randomMask, seed) & 15) <= 7)
                        particle->flags |= 4;
                    else
                        particle->flags &= ~4;
                    particle->flags &= ~1;
                    particle->position = *position;
                    particle->palette = palette;
                    particle->tile = resource->tileBase + gImpactParticleTiles[options];
                    particle->priority = group->priority;
                    Effect_EnsureLinked(sprite, 0);
                    vector = (void *)((u8 *)vector + sizeof(*particle));
                    particle++;
                    sprite += sizeof(*particle);
                } while (--i);
                i = count;
            }
            if (i < 8) {
                u32 inactive = 0, hidden = 1;
                u32 offset = i * sizeof(struct ParticleGroupParticle);
                struct ParticleGroupParticle *particle =
                    (struct ParticleGroupParticle *)(offset + (u32)pool->particles);
                do {
                    particle->active = inactive;
                    particle->flags |= hidden;
                    particle++;
                    i++;
                } while (i < 8);
            }
            break;
        }
    }

    return 0;
}

s32 ImpactParticleGroup_SpawnRadial(s32 count, s32 options, struct ContactPosition *position,
                                    s32 angle, s32 angleRange, s32 speed, s32 speedRange,
                                    s32 vertical, s32 verticalRange, s32 lifetime, s32 lifetimeMask)
{
    return SpawnInline(count, options, position, angle, angleRange, speed, speedRange, vertical,
                       verticalRange, lifetime, lifetimeMask);
}

/* Tile offset of each particle type within its graphics (.data); entry 0x27 is the shadow. */
u32 gImpactParticleTiles[40] = {
    0,    0,    8,    9,    0xF,  0xC,  0xD,  0xE,  0x10, 0x1C, 0x13, 0x14, 0x15, 0x16,
    0x17, 0x18, 0x19, 0x1A, 0x12, 0x11, 0x1B, 0,    1,    2,    3,    4,    5,    6,
    7,    8,    9,    0xA,  0xB,  0xC,  0xD,  0xE,  0xF,  5,    0x12, 0xA,
};

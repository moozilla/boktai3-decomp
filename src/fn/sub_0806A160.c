// MATCHING_CONCESSION: register-pinning
#include "global.h"

#include "spark_particle.h"
#include "engine.h"
#include "ram.h"

extern const s16 gUnk_086149C4[];
s32 Mod(s32, s32);
void Effect_SetPalette(void *, u32);
u32 Anim_SetSequence(void *, void *, u32, u32, u32);

static inline u32 SparkParticle_NextRandom(const u16 *table)
{
    u32 index = gRandomIndex + 1;
    u32 mask = 1023;
    index &= mask;
    mask = index;
    gRandomIndex = mask;
    return table[mask];
}

static inline s32 SparkParticle_ShiftTowardZero(s32 value, s32 shift)
{
    if (value >= 0)
        return value >> shift;
    return -((-value) >> shift);
}
#define SPARK_RANDOM_OFFSET(table, range)                                                          \
    (Mod(SparkParticle_NextRandom(table), (range)) - SparkParticle_ShiftTowardZero((range), 1))

struct SparkParticleBody {
    struct SparkParticleSprite sprite;
    struct SparkParticleMotion motion;
};

// confidence=low: emits up to count sparks into free slots of the 48-entry pool, placed around pos with optional per-axis spread, moving at angle and speed, with a palette and animation chosen by kind.
s32 SparkParticle_Spawn(const struct ContactPosition *pos, u8 count,
                        const struct ContactPosition *spread, s32 angle, s32 speed,
                        s32 verticalRange, s32 kind, u32 priority)
{
    struct SparkParticlePool *pool;
    struct SparkParticleMotion *motion;
    struct SparkParticleSprite *paletteSprite;
    struct SparkParticleBody *body;
    s32 index;
    s32 sequence;
    const u16 *randomTable;
    struct DisplaySequenceState *animation;

    pool = gSparkParticlePool;
    if (pool == NULL) {
        pool = SparkParticle_CreatePool();
        if (pool == NULL) {
            return 0;
        }
    }

    index = 0;
    {
        register const u16 *tableArg asm("r1") = gRandomTable;
        randomTable = tableArg;
    }
    motion = (struct SparkParticleMotion *)&pool->particles[0].velocity;
    paletteSprite = &pool->particles[0].sprite;
    body = (struct SparkParticleBody *)paletteSprite;
    animation = &pool->particles[0].sequence;
    for (; index < 48;
         motion = (struct SparkParticleMotion *)((u8 *)motion + sizeof(struct SparkParticle)),
         body = (struct SparkParticleBody *)((u8 *)body + sizeof(struct SparkParticle)),
         paletteSprite =
             (struct SparkParticleSprite *)((u8 *)paletteSprite + sizeof(struct SparkParticle)),
         animation =
             (struct DisplaySequenceState *)((u8 *)animation + sizeof(struct SparkParticle)),
         index++) {
        if (motion->active != 0) {
            continue;
        }

        if (spread != NULL) {
            if (spread->x == 0) {
                body->sprite.position.x = pos->x;
            } else {
                s32 offset = SPARK_RANDOM_OFFSET(randomTable, spread->x);
                body->sprite.position.x = offset + pos->x;
            }
            if (spread->y == 0) {
                body->sprite.position.y = pos->y;
            } else {
                s32 offset = SPARK_RANDOM_OFFSET(randomTable, spread->y);
                body->sprite.position.y = offset + pos->y;
            }
            if (spread->z == 0) {
                body->sprite.position.z = pos->z;
            } else {
                s32 offset = SPARK_RANDOM_OFFSET(randomTable, spread->z);
                body->sprite.position.z = offset + pos->z;
            }
        } else {
            body->sprite.position.x = pos->x;
            body->sprite.position.y = pos->y;
            body->sprite.position.z = pos->z;
        }
        body->sprite.flags &= ~1;
        body->sprite.priority = priority;

        motion->active = 1;
        ZeroFill8(&motion->velocity);

        if (speed != 0) {
            s32 product;
            struct ContactPosition *velocity = &motion->velocity;
            product = gUnk_086149C4[(angle + 0x40) & 0xFF] * speed;
            velocity->x = SparkParticle_ShiftTowardZero(product, 12);
            velocity->y = 0;
            product = gUnk_086149C4[angle & 0xFF] * speed;
            velocity->z = SparkParticle_ShiftTowardZero(product, 12);
        }
        if (verticalRange == 0) {
            body->motion.velocity.y = Mod(SparkParticle_NextRandom(randomTable), 0x20);
        } else {
            body->motion.velocity.y = Mod(SparkParticle_NextRandom(randomTable), verticalRange);
        }

        switch (kind) {
            case 0:
                sequence = 0xF;
                Effect_SetPalette(paletteSprite, 1);
                break;
            case 1:
                sequence = 0xF;
                Effect_SetPalette(paletteSprite, 1);
                break;
            case 2:
                sequence = 0x10;
                Effect_SetPalette(paletteSprite, 0);
                break;
            case 3:
                sequence = 0x11;
                Effect_SetPalette(paletteSprite, 0);
                break;
            default:
                sequence = 0xF;
                Effect_SetPalette(paletteSprite, 0);
                break;
        }
        {
            const void *resource = pool->sequenceResource;
            register s32 sequenceArg asm("r2") = sequence;
            Anim_SetSequence(animation, (void *)resource, sequenceArg, 0, 0);
        }
        pool->activeCount++;

        count--;
        if (count == 0) {
            return 1;
        }
    }
    return 1;
}

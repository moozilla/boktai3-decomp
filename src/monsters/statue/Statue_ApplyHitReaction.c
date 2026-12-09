#include "global.h"
#include "engine/math/hit_spark_random.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "monsters/statue.h"
struct Vec {
    u16 x, y, z, pad;
};
/* Per-axis spread of the sparks a hit throws. */
static const struct Vec sSparkSpread = {0x20, 0x20, 0x20};
void Collision_CalculateDamageResponse(void *, void *);
void Sound_PlaySong(u32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void SceneHud_SetTimedState(void *, s32, s32, s32, s32, s32);
void PlayerStats_AddContactHundredths(void *, void *, s32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void Statue_ApplyHitReaction(struct ContactCollider *source, struct ContactCollider *hit,
                             struct Statue *statue)
{
    struct {
        struct Vec position, velocity;
    } frame;

    Collision_CalculateDamageResponse(source, hit);
    if (hit->responseValue) {
        hit->cost = 0;
        hit->costFlags = 0;
    } else {
        statue->damage = hit->cost;
        statue->colliderHitFlags = source->contactFlags;
        statue->collider.responseValue = source->responseValue;
        if (source->reactionFlags & 0x40) {
            statue->collider.responseValue = 0x26;
            statue->flash = 8;
            Sound_PlaySong(0x211);
            DamageNumberDisplay_Show(&statue->collider, statue->damage, 0,
                                     &statue->collider.position, &statue->collider.offset, 1);
            SceneHud_SetTimedState(statue->owner, statue->hp, statue->maxHp, statue->hudStyle,
                                   statue->collider.costFlags == 4, statue->hudTime);
        }
        if (!(source->reactionFlags & 0x40))
            PlayerStats_AddContactHundredths(source, hit, 0);
        if (source->reactionFlags & (u16)statue->sparkMask) {
            s32 i;
            struct Vec *vel = &frame.velocity;
            struct Vec *pos = &frame.position;
            u32 *index = &gRandomIndex;
            u32 limit = 0x3ff;
            u32 mask = 0x7f;
            for (i = 2; i >= 0; i--) {
                u32 random;
                u32 value;
                u32 sample;
                u32 x;
                frame.velocity = sSparkSpread;
                frame.position = *(struct Vec *)&statue->sprite.position;
                value = (u32)gRandomTable;
                random = HitSpark_NextIndex(*index, limit);
                sample = HitSpark_Sample(value, random);
                x = pos->x - 0x40;
                sample &= mask;
                x += sample;
                pos->x = x;
                random = HitSpark_NextIndex(random, limit);
                pos->y += (u8)HitSpark_Sample(value, random);
                random = HitSpark_NextIndex(random, limit);
                *index = random;
                sample = HitSpark_Sample(value, random);
                x = pos->z - 0x40;
                sample &= mask;
                x += sample;
                pos->z = x;
                value = 0;
                SparkParticle_Spawn(&frame.position, 1, vel, value, 3, 8, 2, 2);
            }
        }
    }
}

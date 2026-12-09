#include "global.h"
#include "monsters/cannons/vulcan_cannon_worker.h"
#include "engine/math/hit_spark_random.h"
#include "engine/engine.h"
/* Per-axis spread of the sparks a hit throws. */
static const struct ContactPosition sSparkSpread = {0x20, 0x20, 0x20};
void Collision_CalculateDamageResponse(void *, void *);
void Sound_PlaySong(u32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void SceneHud_SetTimedState(void *, s32, s32, s32, s32, s32);
void PlayerStats_AddContactHundredths(void *, void *, s32);
void SparkParticle_Spawn(const void *, s32, const void *, s32, s32, s32, s32, s32);
void VulcanCannon_ApplyHitReaction(struct ContactCollider *source, struct ContactCollider *hit,
                                   struct VulcanCannon *target)
{
    struct {
        struct ContactPosition position, velocity;
    } frame;
    Collision_CalculateDamageResponse(source, hit);
    if (hit->responseValue) {
        hit->cost = 0;
        hit->costFlags = 0;
    } else {
        target->damage = hit->cost;
        target->colliderHitFlags = source->contactFlags;
        target->collider.responseValue = source->responseValue;
        if (source->reactionFlags & 0x40) {
            target->collider.responseValue = 0x26;
            target->flash = 8;
            Sound_PlaySong(0x211);
            DamageNumberDisplay_Show(&target->collider, target->damage, 0,
                                     &target->collider.position, &target->collider.offset, 1);
            SceneHud_SetTimedState(target->owner, target->hp, target->maxHp, target->hudStyle,
                                   target->collider.costFlags == 4, target->hudDuration);
        }
        if (!(source->reactionFlags & 0x40))
            PlayerStats_AddContactHundredths(source, hit, 0);
        if (source->reactionFlags & (u16)target->bodyPower) {
            s32 i;
            struct ContactPosition *src = &target->display.position;
            struct ContactPosition *vel = &frame.velocity;
            struct ContactPosition *pos = &frame.position;
            u32 *index = &gRandomIndex;
            u32 limit = 0x3ff;
            u32 mask = 0x7f;
            for (i = 2; i >= 0; i--) {
                u32 random;
                u32 value;
                u16 sample;
                u32 x;
                frame.velocity = sSparkSpread;
                frame.position = *src;
                value = (u32)gRandomTable;
                random = HitSpark_NextIndex(*index, limit);
                sample = HitSpark_Sample(value, random);
                x = (u16)pos->x - 0x40;
                sample &= mask;
                x += sample;
                pos->x = x;
                random = HitSpark_NextIndex(random, limit);
                pos->y += (u8)HitSpark_Sample(value, random);
                random = HitSpark_NextIndex(random, limit);
                *index = random;
                {
                    u16 last = HitSpark_Sample(value, random);
                    x = (u16)pos->z - 0x40;
                    last &= mask;
                    x += last;
                    pos->z = x;
                }
                value = 0;
                SparkParticle_Spawn(&frame.position, 1, vel, value, 3, 8, 2, 2);
            }
        }
    }
}

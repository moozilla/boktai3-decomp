#include "scene/collision/contact_actor.h"
#include "scene/motion/scene_actor_charge_offset.h"
#include "engine/math/monster_particle_random.h"
#include "scene/terrain/terrain_sampling.h"

void ContactActor_SetDirectionalSequence(struct ContactActorPool *, struct ContactActor *, u32);

#define CONTACT_ACTOR_DRAW_MASKED(output_, samples_, mask_)                                        \
    do {                                                                                           \
        gRandomIndex = (gRandomIndex + 1) & 1023;                                                  \
        (output_) = ParticleRandom_ReadCursor((samples_), &gRandomIndex) & (mask_);                \
    } while (0)

#define CONTACT_ACTOR_POLAR_OFFSET(out_, angle_, length_)                                          \
    do {                                                                                           \
        struct ContactPosition *result_ = (out_);                                                  \
        u8 direction_ = (angle_);                                                                  \
        s32 radius_ = (length_);                                                                   \
        result_->x = SceneActor_ChargeComponent(gSineTable[(direction_ + 64) & 255] * radius_);    \
        result_->y = 0;                                                                            \
        result_->z = SceneActor_ChargeComponent(gSineTable[direction_] * radius_);                 \
    } while (0)

static inline u32 headingTo(const struct ContactPosition *from, const struct ContactPosition *to)
{
    return Math_Atan2(to->x - from->x, to->z - from->z);
}

static inline s32 distanceSq(const struct ContactPosition *a, const struct ContactPosition *b)
{
    s32 dx = a->x - b->x;
    s32 dz = a->z - b->z;
    return dx * dx + dz * dz;
}

static inline void addPosition(struct ContactPosition *out, const struct ContactPosition *base,
                               const struct ContactPosition *delta)
{
    out->x = base->x + delta->x;
    out->y = base->y + delta->y;
    out->z = base->z + delta->z;
}

void ContactActor_UpdateRetreat(struct ContactActorPool *pool, struct ContactActor *slot, s32 index)
{
    struct ContactPosition delta;

    if (slot->enter) {
        u32 sampleOrigin;
        u32 angle;
        s32 radius;
        s32 jitter;
        const u16 *offsetSamples;

        slot->enter = 0;
        ContactCollider_SetFlags(&slot->healthCollider, 4);
        pool->retreatCenter.y = Terrain_SampleHeight(&pool->retreatCenter);

        /* Pick an offset of 16 to 143 units. The height and initial steering draws
         * use the same cursor with the saved numeric origin. */
        PARTICLE_RANDOM_CAPTURE_ORIGIN(sampleOrigin);
        PARTICLE_RANDOM_SAVE_ORIGIN(offsetSamples, (const u16 *)RANDOM_TABLE_ADDR);
        CONTACT_ACTOR_DRAW_MASKED(angle, offsetSamples, 255);
        CONTACT_ACTOR_DRAW_MASKED(radius, offsetSamples, 127);
        CONTACT_ACTOR_POLAR_OFFSET(&delta, angle, radius + 16);
        addPosition(&slot->destination, &pool->retreatCenter, &delta);

        slot->targetHeight = (ParticleRandom_ReadRelativeSample(sampleOrigin, gRandomTable) & 511) +
                             slot->desiredHeight;
        slot->direction = headingTo(&slot->position, &slot->destination);
        jitter = (ParticleRandom_ReadRelativeSample(sampleOrigin, gRandomTable) & 15) - 8;
        slot->direction += jitter;
        slot->steeringTimer =
            (ParticleRandom_ReadRelativeSample(sampleOrigin, gRandomTable) & 7) + 8;
        slot->speed = 16;
    }

    if (!slot->steeringTimer) {
        s32 jitter;

        slot->direction = headingTo(&slot->position, &slot->destination);
        jitter = (ParticleRandom_ReadDirectSample(gRandomTable) & 3) - 1;
        slot->direction += jitter;
        slot->steeringTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 8;
    } else
        slot->steeringTimer--;

    CONTACT_ACTOR_POLAR_OFFSET(&delta, slot->direction, slot->speed);
    addPosition(&slot->position, &slot->position, &delta);
    ContactActor_SetDirectionalSequence(pool, slot, 0);
    if (distanceSq(&slot->destination, &slot->position) <= 16383)
        ContactActor_EnterState(slot, 7);
    else
        slot->stateFrame++;
}

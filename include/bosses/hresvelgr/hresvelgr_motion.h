#ifndef GUARD_HRESVELGR_MOTION_H
#define GUARD_HRESVELGR_MOTION_H

#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "bosses/hresvelgr/motion_entry_layout.h"
#include "engine/engine.h"
#include "engine/math/random.h"
#include "gba/syscall.h"
#include "scene/motion/contact_position_motion.h"

struct HresvelgrBurstPair {
    u32 value[2];
};

extern const struct HresvelgrBurstPair gHresvelgrBurstSequences;
extern const struct HresvelgrBurstPair gHresvelgrAdjacentBurstSequences;

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, struct AnimSprite *,
                            struct AnimSpriteResource *, u32, u32, u32);
void Hresvelgr_SetCosineScaledVelocity(struct HresvelgrTravelActor *, s32, s32);
void Hresvelgr_SetSineScaledVelocity(struct HresvelgrTravelActor *, s32, s32);

static inline s32 Hresvelgr_RandomTravelAngle(const struct HresvelgrTravelActor *actor)
{
    s32 sample = Random_NextSample();
    s32 base = actor->side << 6;
    s32 offset = (sample >> 3) % 32 + 112;

    return base + offset;
}

static inline void Hresvelgr_OffsetTravelTarget(struct ContactPosition *target,
                                                const struct ContactPosition *player)
{
    target->x += player->x;
    target->y += player->y;
    target->z += player->z;
}

static inline void Hresvelgr_SetVolleyOrigin(struct ContactPosition *out,
                                             const struct ContactPosition *position,
                                             const struct ContactPosition *offset)
{
    out->x = position->x + offset->x;
    out->y = position->y + offset->y;
    out->z = position->z + offset->z;
}

static inline void Hresvelgr_SetSpeed(struct ContactPosition *v, s32 speed)
{
    u16 length = Sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length) {
        v->x = Div(v->x * speed, length);
        v->y = Div(v->y * speed, length);
        v->z = Div(v->z * speed, length);
    }
}

/* The direction is measured in 256ths of a turn. */
static inline void Hresvelgr_SetWaveVelocity(struct ContactPosition *velocity, s16 direction,
                                             s32 speed)
{
    velocity->x = SceneActor_ChargeComponent(gSineTable[(direction + 64) & 255] * speed);
    velocity->y = 0;
    velocity->z = SceneActor_ChargeComponent(speed * gSineTable[direction & 255]);
}

static inline void Hresvelgr_EmitMotionBurst(struct ContactPosition *emitter)
{
    s32 i;

    for (i = 0; i < 4; ++i) {
        struct ContactPosition delta = {0};

        delta.x = (Random_NextSample() & 15) - 8;
        delta.y = Random_NextSample() & 7;
        delta.z = (Random_NextSample() & 15) - 8;
        HresvelgrMotion_CreateWithDelta(emitter, &delta, Random_NextSample() % 4, 60);
    }
}

static inline void Hresvelgr_StartMotionBurst(struct HresvelgrTravelActor *actor)
{
    actor->base.actionChanged = 0;
    Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 4);
    actor->renderShake = 8;
    Hresvelgr_EmitMotionBurst(&actor->animation.position);
    Sound_PlaySong(0x4D1);
}

#endif

#include "global.h"
#include "bosses/ratatosk/ratatosk_particle.h"
#include "scene/collision/contact_swarm.h"
#include "engine/video/display_sequence_sprite.h"
#include "engine/ram.h"
#include "objects/sun_orb/sun_orb_effect.h"

s32 OrbitEffect_UpdateExpansion(struct OrbitEffect *, s32);
s32 OrbitEffect_FireVolley(struct OrbitEffect *, s32);
s32 OrbitEffect_UpdateContraction(struct OrbitEffect *, s32);
s32 RisingActor_AdvanceHeight(struct OrbitEffect *, s32);
s32 RisingActor_LowerHeight(struct OrbitEffect *, s32);
static s32 (*sRatatoskAnimatedParticleHandlers[])() = {
    Ratatosk_OnAnimatedParticleUpdate, Ratatosk_UpdateParticleFallAndWander,
    OrbitEffect_UpdateExpansion,       OrbitEffect_FireVolley,
    OrbitEffect_UpdateContraction,     RisingActor_AdvanceHeight,
    RisingActor_LowerHeight,
};
extern const s16 gSineTable[];
void Sprite_LinkToList(void *, s32);
static inline s32 Scale(s32 x)
{
    return x >= 0 ? x >> 12 : -((-x) >> 12);
}
extern const u16 gEffectRandomSamples[];
static inline u32 RandomSample(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gEffectRandomSamples[gEffectRandomTableIndex];
}
// Initialize one particle with a random appearance, animation, and flip state.
s32 Ratatosk_SpawnAnimatedParticle(struct RatatoskParticleConfig *config,
                                   struct ContactPosition *position)
{
    struct RatatoskParticlePool *pool = gRatatoskParticlePool;
    struct RatatoskParticle *e;
    s32 slot;
    u32 kind;
    struct ContactPosition *vel;
    s32 angle;
    s32 speed;
    u16 type;
    if (!pool) {
        Ratatosk_CreateAnimatedParticlePool();
        return -1;
    }
    e = Ratatosk_FindFreeAnimatedParticle(pool, &slot);
    if (!e)
        return -1;
    Ratatosk_SetAnimatedParticleUpdateCallback(config,
                                               sRatatoskAnimatedParticleHandlers[config->behavior]);
    Memory_Copy(&e->config, config, sizeof(*config));
    e->age = 0;
    e->fallSpeed = e->config.initialFallSpeed;
    vel = &e->velocity;
    angle = config->angle;
    speed = config->speed;
    vel->x = Scale(gSineTable[(angle + 64) & 255] * speed);
    vel->y = 0;
    vel->z = Scale(gSineTable[angle & 255] * speed);
    e->sprite.position = *position;
    e->config.appearanceFlags = 0;
    kind = RandomSample() & 3;
    if (kind == 3)
        kind = 1;
    e->config.appearanceFlags = kind;
    type = kind;
    /* TODO: allocation-only guard; 1 is always 0, 1 or 2 here. */
    if (type >= 3 && (type & ~15))
        return -1;
    if ((e->config.appearanceFlags & 15) <= 1) {
        if (RandomSample() & 1) {
            Anim_SetSequence(&e->sequence, pool->sequenceResource, 1, 0, 0);
            DisplaySequence_StepSprite(&e->sprite, &e->sequence);
        } else {
            struct DisplaySequenceSprite *draw;
            u32 frame;
            s32 variant = RandomSample() & 7;
            if (variant > 5)
                variant = 5;
            e->config.appearanceFlags |= variant << 12;
            frame = e->config.appearanceFlags >> 12;
            draw = &e->sprite;
            draw->frame = frame + 3;
            e->config.appearanceFlags |= 0x200;
        }
    } else {
        struct DisplaySequenceSprite *draw;
        u32 frame;
        e->config.appearanceFlags |= (RandomSample() & 3) << 12;
        frame = e->config.appearanceFlags >> 12;
        draw = &e->sprite;
        draw->frame = frame + 0x26;
        e->config.appearanceFlags |= 0x200;
    }
    if (RandomSample() & 1) {
        e->sprite.flags |= 4;
        e->sequence.flags |= 1;
        e->config.appearanceFlags |= 0x10;
    }
    if (RandomSample() & 1) {
        e->sprite.flags |= 8;
        e->sequence.flags |= 2;
        e->config.appearanceFlags |= 0x20;
    }
    if (((e->config.appearanceFlags & 15) != 2) && (!(e->config.appearanceFlags & 0x200))) {
        if (RandomSample() & 1) {
            e->sequence.flags |= 4;
            e->config.appearanceFlags |= 0x100;
        }
    }
    e->sprite.flags &= ~1;
    Sprite_LinkToList(&e->sprite, 0);
    e->sprite.priority = 1;
    pool->mask |= 1 << slot;
    pool->activeCount++;
    return slot;
}

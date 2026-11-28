#include "effects/particles/scene_particle_burst.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "system/game_state/game_state_flags.h"
// confidence=low: spawns pooled particles with optional velocity ranges and position jitter.
struct SceneParticleBurstPool *SceneParticleBurst_EnsureSingleton(u32, u32);
struct SceneParticleBurstSlot *SceneParticleBurst_AllocateSlot(struct SceneParticleBurstPool *);
s32 Mod(s32, s32);
void ParticleSprite_Initialize(void *, const void *, u32);
void Effect_SetOrigin(void *, s32, s32);
#include "engine/math/monster_particle_random.h"
s32 SceneParticleBurst_CreateWithRanges(const struct ContactPosition *position,
                                        const struct ContactPosition *velocity,
                                        const struct ContactPosition *jitter, s32 count,
                                        u32 priority, u32 flip, u32 flags)
{
    struct SceneParticleBurstPool *pool;
    struct SceneParticleEffect *effect;
    s32 i;

    if (!position)
        return -1;
    pool = gSceneParticleBurstPool;
    if (!pool) {
        pool = SceneParticleBurst_EnsureSingleton(0, 0);
        if (!pool)
            return -1;
    }
    for (i = 0; i < count; i++) {
        struct SceneParticleBurstSlot *slot = SceneParticleBurst_AllocateSlot(pool);
        s16 sequence;

        if (!slot)
            return -1;
        effect = &pool->effects[slot->index];
        slot->position = *position;
        if (jitter->x)
            slot->position.x +=
                Mod(ParticleRandom_ReadSample(gRandomTable), jitter->x * 2) - jitter->x;
        if (jitter->y)
            slot->position.y +=
                Mod(ParticleRandom_ReadSample(gRandomTable), jitter->y * 2) - jitter->y;
        if (jitter->z)
            slot->position.z +=
                Mod(ParticleRandom_ReadSample(gRandomTable), jitter->z * 2) - jitter->z;
        if (!velocity) {
            slot->velocity.x = 0;
            slot->velocity.y = 0;
            slot->velocity.z = 0;
        } else {
            struct ContactPosition value;

            if (!velocity->x)
                value.x = 0;
            else
                value.x = Mod(ParticleRandom_ReadSample(gRandomTable), velocity->x);
            if (!velocity->y)
                value.y = 0;
            else
                value.y = Mod(ParticleRandom_ReadSample(gRandomTable), velocity->y);
            if (!velocity->z)
                value.z = 0;
            else
                value.z = Mod(ParticleRandom_ReadSample(gRandomTable), velocity->z);
            slot->velocity = value;
        }
        slot->delay = Mod(ParticleRandom_ReadSample(gRandomTable), 16);
        ParticleSprite_Initialize(effect, pool->graphicsResource, 0);
        Effect_SetOrigin(effect, -8, -8);
        sequence = GameState_TestWorldFlags(8) ? 14 : 13;
        Anim_SetSequence(&pool->sequences[slot->index], pool->sequenceResource, sequence, 0,
                         (u8)(Mod(ParticleRandom_ReadSample(gRandomTable), 2) | flip));
        effect->flags |= 0x201;
        effect->priority = priority;
        slot->state = 1;
        slot->flags = flags;
    }
    return 0;
}

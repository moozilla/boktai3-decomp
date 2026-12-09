#include "global.h"
#include "bosses/ratatosk/ratatosk_small_particle.h"
#include "scene/collision/contact_swarm.h"
#include "engine/ram.h"
#include "player/cutscene/player_cue_sequence.h"
void SlotMotion_UpdateNone(void);
s32 RatatoskParticle_UpdateFall(struct Particle *);
s32 RatatoskParticle_ReturnZero(void);
static void *sRatatoskParticleHandlers[] = {
    SlotMotion_UpdateNone,
    RatatoskParticle_UpdateFall,
    RatatoskParticle_ReturnZero,
};
extern const s16 gSineTable[];
struct ParticlePool *Ratatosk_CreateParticlePool(void);
struct Particle *Ratatosk_FindFreeParticle(struct ParticlePool *, s32 *);
void Ratatosk_SetParticleUpdateCallback(void *, void *);
void Anim_RestartSequence(void *, void *, u32, u32, u32);
void Sprite_LinkToList(void *, s32);
static inline s32 Scale(s32 x)
{
    return x >= 0 ? x >> 12 : -((-x) >> 12);
}
s32 SceneParticles_SpawnAtPosition(struct ParticleConfig *config, struct ContactPosition *position)
{
    struct ParticlePool *pool = gParticlePool;
    struct Particle *e;
    s32 slot;
    struct ContactPosition *vel;
    s32 angle;
    s32 speed;

    if (!pool) {
        Ratatosk_CreateParticlePool();
        return -1;
    }
    e = Ratatosk_FindFreeParticle(pool, &slot);
    if (!e)
        return -1;
    Ratatosk_SetParticleUpdateCallback(config, sRatatoskParticleHandlers[config->kind]);
    Memory_Copy(&e->config, config, sizeof(e->config));
    e->age = 0;
    e->fallDistance = 0;
    e->fallSpeed = 0;
    vel = &e->velocity;
    angle = config->angle;
    speed = config->mode;
    vel->x = Scale(gSineTable[(angle + 64) & 255] * speed);
    vel->y = 0;
    vel->z = Scale(gSineTable[angle & 255] * speed);
    e->sprite.position = *position;
    if (e->config.kind != 2)
        Anim_SetSequence(&e->sequence, pool->sequenceResource, 4, 0, 0);
    else
        Anim_RestartSequence(&e->sequence, pool->sequenceResource, 5, 0, 0);
    PlayerCue_StepSequence(&e->sprite, &e->sequence);
    e->sprite.flags &= ~1;
    Sprite_LinkToList(&e->sprite, 0);
    e->sprite.priority = 2;
    pool->mask |= 1 << slot;
    pool->activeCount += 1;
    return slot;
}

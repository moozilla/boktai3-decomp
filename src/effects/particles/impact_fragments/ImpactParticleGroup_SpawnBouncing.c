#include "effects/effect_group.h"
#include "effects/particles/particle_group.h"
#include "engine/engine.h"
#include "engine/ram.h"
// confidence=low: fills the first inactive group with randomized bouncing particles.
extern u32 ImpactParticle_Tiles[];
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
    *rng = r;
    r *= 2;
    return *(u16 *)(r + (u32)table);
}
static inline const struct ContactPosition *ReadOrigin(const struct ContactPosition *const *value)
{
    return *value;
}
static inline s32 SpawnInline(s32 count, s32 options, const struct ContactPosition *position,
                              const struct ContactPosition *velocityArg,
                              const struct ContactPosition *spread, s32 lifetime, s32 lifetimeMask)
{
    const struct ContactPosition *velocity = velocityArg;
    struct ParticleGroupManager *manager = gParticleGroupManager;
    struct ParticleGroup *group;
    struct ParticleGroup *pool;
    u32 *seed;
    s32 priority;
    s32 j;
    s32 i;
    struct ParticleGroupGraphics *resource;
    if (!manager) {
        manager = ImpactParticleManager_Create(0, 0);
        if (!manager)
            return -1;
    }
    priority = options >> 8;
    options &= 255;
    if (count > 8)
        count = 8;
    if (options <= 20)
        resource = manager->small;
    else
        resource = manager->large;
    j = 0;
    seed = &gRandomIndex;
    pool = manager->groups;
    group = manager->groups;
    for (; j < 6; group++, pool++, j++) {
        if (!group->active) {
            group->active = 1;
            group->type = *((u8 *)&options);
            group->count = count;
            if (priority > 0)
                group->priority = priority - 1;
            else
                group->priority = 2;
            i = 0;
            if (i < count) {
                u16 *table = (u16 *)(0x0203B400 + (group->type >> 8));
                struct ParticleGroupParticle *particle;
                u8 *sprite;
                u32 randomMask;
                particle = pool->particles;
                sprite = (u8 *)&pool->particles[0].flags;
                randomMask = 0x3ff;
                i = count;
                do {
                    particle->active = 1;
                    particle->unknown1 = 1;
                    particle->timer = 0;
                    particle->lifetime =
                        lifetime + (Random(table, randomMask, seed) & lifetimeMask);
                    particle->cell = CellIndex((struct ContactPosition *)ReadOrigin(&position));
                    particle->height = position->y;
                    if (spread->x) {
                        particle->velocity.x =
                            velocity->x + Mod(Random(table, randomMask, seed), spread->x);
                    } else
                        particle->velocity.x = velocity->x;
                    if (spread->y) {
                        particle->velocity.y =
                            velocity->y + Mod(Random(table, randomMask, seed), spread->y);
                    } else
                        particle->velocity.y = velocity->y;
                    if (spread->z) {
                        particle->velocity.z =
                            velocity->z + Mod(Random(table, randomMask, seed), spread->z);
                    } else
                        particle->velocity.z = velocity->z;
                    if ((Random(table, randomMask, seed) & 15) <= 7)
                        particle->flags |= 4;
                    else
                        particle->flags &= ~4;
                    particle->flags &= ~1;
                    particle->position = *position;
                    particle->tile = resource->tileBase + ImpactParticle_Tiles[options];
                    particle->priority = group->priority;
                    Effect_EnsureLinked(sprite, 0);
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
s32 ImpactParticleGroup_SpawnBouncing(s32 count, s32 options,
                                      const struct ContactPosition *position,
                                      const struct ContactPosition *velocity,
                                      const struct ContactPosition *spread, s32 lifetime,
                                      s32 lifetimeMask)
{
    return SpawnInline(count, options, position, velocity, spread, lifetime, lifetimeMask);
}

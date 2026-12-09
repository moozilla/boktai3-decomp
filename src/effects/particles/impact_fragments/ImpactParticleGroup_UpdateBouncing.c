#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "effects/particles/particle_group.h"
#include "effects/shadows/terrain_shadow.h"
// confidence=low: integrates group particles and bounces them against terrain.
extern u32 gImpactParticleTiles[];
void Effect_Remove(void *);
static inline u32 CoordinateBits(const s16 *coordinate)
{
    return (u16)*coordinate;
}
static inline int CellIndex(struct ContactPosition *p)
{
    int x = (s16)CoordinateBits(&p->x) >> 8;
    int z = (s16)CoordinateBits(&p->z) >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0xffff;
    return gTerrainMap->rows[z] + x;
}
static inline int Scale(int a, int b)
{
    int v = a * b;
    if (v >= 0)
        return v >> 6;
    return -(-v >> 6);
}
void ImpactParticleGroup_UpdateBouncing(struct ParticleGroupManager *manager,
                                        struct ParticleGroup *group)
{
    int i;
    int alive;
    u32 shadowTile = gImpactParticleTiles[0x27];
    struct ParticleGroupParticle *particle;
    u32 *sprite;
    alive = 0;
    i = 0;
    if (i < group->count) {
        union ParticleRandomTableSource source;
        const u16 *table;
        source.halves[0] = (u16)RANDOM_TABLE_ADDR;
        source.halves[1] = RANDOM_TABLE_ADDR >> 16;
        table = ParticleRandom_GetTable(&source);
        particle = group->particles;
        sprite = &group->particles[0].flags;
        do {
            if (particle->active) {
                u16 index = CellIndex(&particle->position);
                struct ParticleGroupGraphics *resource;
                int height;
                if (group->type <= 20)
                    resource = manager->small;
                else
                    resource = manager->large;
                particle->position.x += particle->velocity.x;
                particle->position.z += particle->velocity.z;
                particle->height += particle->velocity.y;
                particle->velocity.y--;
                if (index != 0xffff) {
                    height = (ShadowTerrain_Cell(index)->height & 15) << 8;
                    if (particle->height < height) {
                        if (index != particle->cell) {
                            if (abs(index - particle->cell) == 1) {
                                u32 random = ParticleRandom_ReadDirectSample(table);
                                particle->velocity.x =
                                    -Scale(particle->velocity.x, (random & 7) + 50);
                                if (index - particle->cell < 0)
                                    particle->position.x = (particle->position.x & ~255) + 256;
                                else
                                    particle->position.x = (particle->position.x & ~255) - 1;
                            } else {
                                u32 random = ParticleRandom_ReadDirectSample(table);
                                particle->velocity.z =
                                    -Scale(particle->velocity.z, (random & 7) + 50);
                                if (index - particle->cell < 0)
                                    particle->position.z = (particle->position.z & ~255) + 256;
                                else
                                    particle->position.z = (particle->position.z & ~255) - 1;
                            }
                        } else
                            particle->height = height;
                        {
                            u32 random = ParticleRandom_ReadDirectSample(table);
                            particle->velocity.y = -Scale(particle->velocity.y, (random & 3) + 55);
                        }
                    }
                    if (ShadowTerrain_HidesShadow(ShadowTerrain_Cell(index)))
                        height = 0xffff;
                } else
                    height = 0xffff;
                particle->cell = index;
                if ((manager->timer & 1) == (i & 1)) {
                    if (height != 0xffff) {
                        particle->position.y = height;
                        particle->tile = resource->tileBase + shadowTile;
                        particle->priority = 3;
                    } else {
                        particle->position.y = particle->height;
                        particle->tile = resource->tileBase + gImpactParticleTiles[group->type];
                        particle->priority = group->priority;
                    }
                } else {
                    particle->position.y = particle->height;
                    particle->tile = resource->tileBase + gImpactParticleTiles[group->type];
                    particle->priority = group->priority;
                }
                if (particle->timer++ >= particle->lifetime) {
                    particle->active = 0;
                    Effect_Remove(sprite);
                } else
                    alive++;
            }
            particle++;
            sprite += sizeof(*particle) / sizeof(*sprite);
            i++;
        } while (i < group->count);
    }
    if (!alive)
        group->active = 0;
}

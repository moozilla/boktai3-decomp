#include "global.h"
#include "engine/engine.h"
#include "effects/particles/particle_group.h"
#include "scene/terrain/terrain_collision.h"
extern u32 gImpactParticleTiles[];
u8 *TerrainModifiers_FindCellOverride(s32, s32);

static inline s32 FrozenGroup_LoadType(struct ParticleGroup *g)
{
    s32 type = g->type;
    if (type < 0)
        type = -1;
    return type;
}

void ImpactParticleGroup_UpdateFrozen(struct ParticleGroupManager *manager,
                                      struct ParticleGroup *group)
{
    struct ParticleGroupParticle *particle;
    u32 shadowTile;
    s32 n;
    u32 type;
    if (group->type <= 8)
        shadowTile = gImpactParticleTiles[0x27];
    else
        shadowTile = gImpactParticleTiles[group->type];
    particle = group->particles;
    for (n = 7; n >= 0; n--) {
        struct ParticleGroupGraphics *graphics;
        u32 cell, height;
        u8 *cellData;
        u32 cellFlags;
        type = FrozenGroup_LoadType(group);
        if (type <= 0x14)
            graphics = (struct ParticleGroupGraphics *)manager->small;
        else
            graphics = (struct ParticleGroupGraphics *)manager->large;
        if (!(particle->flags & 1)) {
            s32 x = particle->position.x >> 8;
            s32 y = particle->position.z >> 8;
            u32 t;
            if (x < 0 || y < 0 || (u32)x >= gTerrainWidth || (u32)y >= gTerrainHeight)
                t = 0xFFFF;
            else
                t = gTerrainMap->rows[y] + x;
            cell = (u16)t;
            if (cell != 0xFFFF) {
                cellData = TerrainModifiers_FindCellOverride(cell, 1);
                if (cellData)
                    cellData = (u8 *)&((struct TerrainCellOverride *)cellData)->cell;
                else
                    cellData = (u8 *)&((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
                if ((cellFlags = ((struct TerrainCell *)cellData)->flags) & 0x20) {
                    height = 0xFFFF;
                    type = group->type;
                } else {
                    cellData = TerrainModifiers_FindCellOverride(cell, 1);
                    if (cellData)
                        cellData = (u8 *)&((struct TerrainCellOverride *)cellData)->cell;
                    else
                        cellData = (u8 *)&((struct TerrainGrid *)gTerrainMap->cells)->cells[cell];
                    height = (((struct TerrainCell *)cellData)->shapeAndHeight & 0xf) << 8;
                    type = group->type;
                }
            } else
                height = cell;
            if ((u8)type <= 8 && (manager->timer & 1) && height != 0xFFFF) {
                particle->position.y = height;
                particle->tile = graphics->tileBase + shadowTile;
            } else {
                particle->position.y = particle->height;
                particle->tile =
                    graphics->tileBase + *(u32 *)((group->type << 2) + (u32)gImpactParticleTiles);
            }
        }
        particle++;
    }
}

#include "scene/terrain/terrain_edge_marker.h"
#include "scene/terrain/terrain_sampling.h"
void ParticleSprite_Initialize(struct TerrainMarkerSprite *, void *, u32);
void SpriteDrawable_SelectTileFrame(struct TerrainMarkerSprite *, void *, u32);
void Effect_SetOrigin(struct TerrainMarkerSprite *, s32, s32);
void TerrainEdgeMarker_Add(union TerrainMarkerPosition *position, s32 direction, s32 kind,
                           s32 preserveHeight)
{
    struct TerrainMarkerManager *manager = ResourceRegistry_GetResource(0xFD22);
    if (manager) {
        void *resource = AnimData_FindEntry(0x1C1A);
        struct TerrainMarkerSprite *marker = &manager->markers[manager->count];
        ParticleSprite_Initialize(marker, resource, 0);
        if (kind == 0)
            SpriteDrawable_SelectTileFrame(marker, resource, 0x33);
        else
            SpriteDrawable_SelectTileFrame(marker, resource, kind + 0x34);
        Effect_SetOrigin(marker, -8, -8);
        marker->position = *position;
        if (!preserveHeight) {
            s32 index = Terrain_GetCellIndex((struct ContactPosition *)position);
            struct TerrainGrid *grid = (struct TerrainGrid *)gTerrainMap->cells;
            struct TerrainCell *cell;
            if (!grid)
                cell = 0;
            else
                cell = &grid->cells[index];
            marker->position.world.y = (cell->shapeAndHeight & 15) * 256 + 128;
        }
        marker->renderMode = 1;
        if (direction) {
            if (direction == 1)
                marker->flags |= 4;
            else if (direction == 2)
                marker->flags |= 12;
            else
                marker->flags |= 8;
        }
        manager->count++;
    }
}

#include "scene/terrain/terrain_cell_probe.h"
#include "player/player.h"
#include "engine/ram.h"

static inline struct TerrainGrid *Terrain_GetGrid(void)
{
    return (struct TerrainGrid *)gTerrainMap->cells;
}

s32 Player_GetForceDirection(struct Player *player)
{
    s32 neighbor;
    s32 octant;

    octant = ((gPlayerBackgroundMode + 112) & 255) >> 5;
    neighbor = 0;
    if (octant & 1) {
        if (octant == 1)
            neighbor = Terrain_GetGrid()->width;
        else if (octant == 3)
            neighbor = -1;
        else if (octant == 5)
            neighbor = -Terrain_GetGrid()->width;
        else if (octant == 7)
            neighbor = 1;
        if ((cellProps(player->recoveryTerrainCell)->shapeAndHeight & 15) <
            (cellProps(player->recoveryTerrainCell + neighbor)->shapeAndHeight & 15))
            return -1;
        octant = (octant + 1) << 5;
        return octant;
    } else {
        s32 x;
        s32 z;

        if (octant == 0)
            neighbor = Terrain_GetGrid()->width + 1;
        else if (octant == 2)
            neighbor = Terrain_GetGrid()->width - 1;
        else if (octant == 4)
            neighbor = -Terrain_GetGrid()->width - 1;
        else if (octant == 6)
            neighbor = -Terrain_GetGrid()->width + 1;
        if ((cellProps(player->recoveryTerrainCell)->shapeAndHeight & 15) <
            (cellProps(player->recoveryTerrainCell + neighbor)->shapeAndHeight & 15))
            return -1;

        /* For a diagonal, also check the edge crossed first within this cell. */
        x = player->position.x & TERRAIN_CELL_OFFSET_MASK;
        z = player->position.z & TERRAIN_CELL_OFFSET_MASK;
        if (octant == 0) {
            if (x > z)
                neighbor = 1;
            else
                neighbor = Terrain_GetGrid()->width;
        } else if (octant == 2) {
            if (x + z > TERRAIN_CELL_SIZE)
                neighbor = Terrain_GetGrid()->width;
            else
                neighbor = -1;
        } else if (octant == 4) {
            if (x > z)
                neighbor = -Terrain_GetGrid()->width;
            else
                neighbor = -1;
        } else if (octant == 6) {
            if (x + z > TERRAIN_CELL_SIZE)
                neighbor = 1;
            else
                neighbor = -Terrain_GetGrid()->width;
        }
        if ((cellProps(player->recoveryTerrainCell)->shapeAndHeight & 15) <
            (cellProps(player->recoveryTerrainCell + neighbor)->shapeAndHeight & 15))
            return -1;
        octant = (octant + 1) << 5;
        return octant;
    }
}

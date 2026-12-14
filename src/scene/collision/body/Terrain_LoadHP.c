#include "global.h"
/* HP resource header: offsets from its start (the nav meshes are optional). */
struct TerrainHeader {
    u32 f0;
    u32 cells;
    u32 boxes;
    u32 paths;
    u32 navMeshes;
};
void *ScriptProc_Start(u32, u16);
struct TerrainHeader *Terrain_UnpackHPResource(void *);
void Terrain_SetGrid(u32);
void Terrain_SetBoxes(u32);
void Terrain_SetPaths(u32);
void Terrain_SetNavMeshes(u32);
/* Loads terrain resource id (tag AE6C) into the current terrain map: grid,
   named boxes, patrol paths and nav meshes; -1 if it is missing. */
s32 Terrain_LoadHP(u32 id)
{
    struct TerrainHeader *unpacked, header;
    void *resource = ScriptProc_Start(0xAE6C, id);
    if (!resource)
        return -1;
    unpacked = Terrain_UnpackHPResource(resource);
    header = *unpacked;
    header.cells += (u32)unpacked;
    header.boxes += (u32)unpacked;
    header.paths += (u32)unpacked;
    if (header.navMeshes)
        header.navMeshes += (u32)unpacked;
    Terrain_SetGrid(header.cells);
    Terrain_SetBoxes(header.boxes);
    Terrain_SetPaths(header.paths);
    Terrain_SetNavMeshes(header.navMeshes);
    return 0;
}

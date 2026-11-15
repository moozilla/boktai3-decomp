#include "global.h"
#include "engine.h"
/* Coordinates use eight fractional bits. */
struct Position {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
struct TerrainProbe {
    u32 x : 16, y : 16, z : 16, w : 16;
};
struct SurfaceTrack {
    u8 blocked;
    u8 pad[3];
    u16 previousCell, cell;
};
u32 sub_0821C254(struct SurfaceTrack *, struct Position *, void *, u8);
void Terrain_SampleSurface(struct SurfaceTrack *, struct Position *, void *);
u32 sub_0821BF5C(struct Position *, struct Position *, u8);
s32 Mod(s32, s32);
s32 Div(s32, s32);
static inline s32 Terrain_GetCell(struct Position *p)
{
    s32 x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
void sub_0821C8F8(struct SurfaceTrack *out, struct Position *pos, struct Position *delta, u32 arg3,
                  u32 arg4, u32 arg5)
{
    s32 extentX = (u16)arg3;
    u16 extentZ = arg4;
    u8 kind = arg5;
    s32 mode = 0;
    struct TerrainProbe destination, corner;
    if (delta->x > 0)
        mode = 0x10;
    else if (delta->x < 0)
        mode = 0x20;
    if (delta->z > 0)
        mode |= 1;
    else if (delta->z < 0)
        mode |= 2;
    out->cell = Terrain_GetCell(pos);
    destination.x = pos->x + delta->x;
    destination.y = pos->y + delta->y;
    destination.z = pos->z + delta->z;
    destination.w = 0x10;
    out->blocked = 0;
    switch (mode) {
        case 0:
            Terrain_SampleSurface(out, pos, &destination);
            break;
        case 0x10:
            corner = destination;
            corner.x += extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            corner = destination;
            corner.x += extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            Terrain_SampleSurface(out, pos, &destination);
            break;
        case 0x20:
            corner = destination;
            corner.x -= extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            corner = destination;
            corner.x -= extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            Terrain_SampleSurface(out, pos, &destination);
            break;
        case 1:
            corner = destination;
            corner.x += extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            corner = destination;
            corner.x -= extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            Terrain_SampleSurface(out, pos, &destination);
            break;
        case 2:
            corner = destination;
            corner.x += extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            corner = destination;
            corner.x -= extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            Terrain_SampleSurface(out, pos, &destination);
            break;
        case 0x11: {
            struct Position xProbe, zProbe;
            u32 xBlocked, zBlocked;
            corner = destination;
            corner.x += extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            xProbe = *pos;
            xProbe.x += delta->x + extentX;
            xBlocked = sub_0821BF5C(pos, &xProbe, kind);
            zProbe = *pos;
            zProbe.z += delta->z + extentZ;
            zBlocked = sub_0821BF5C(pos, &zProbe, kind);
            if (xBlocked && zBlocked) {
                Terrain_SampleSurface(out, pos, &destination);
                break;
            } else if (!xBlocked && !zBlocked) {
                corner.x = ((Mod(out->cell, gTerrainWidth) + 1) << 8) - 1;
                corner.z = ((Div(out->cell, gTerrainWidth) + 1) << 8) - 1;
                corner.x -= extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
            } else if (!xBlocked) {
                sub_0821C254(out, pos, &xProbe, kind);
                xProbe.x -= extentX;
                xProbe.z += delta->z;
                Terrain_SampleSurface(out, pos, &xProbe);
            } else {
                sub_0821C254(out, pos, &zProbe, kind);
                zProbe.x += delta->x;
                zProbe.z -= extentZ;
                Terrain_SampleSurface(out, pos, &zProbe);
            }
            out->blocked = 1;
            break;
        }
        case 0x21: {
            struct Position xProbe, zProbe;
            u32 xBlocked, zBlocked;
            corner = destination;
            corner.x -= extentX;
            corner.z = extentZ + corner.z;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            xProbe = *pos;
            xProbe.x += delta->x - extentX;
            xBlocked = sub_0821BF5C(pos, &xProbe, kind);
            zProbe = *pos;
            zProbe.z += delta->z + extentZ;
            zBlocked = sub_0821BF5C(pos, &zProbe, kind);
            if (xBlocked && zBlocked) {
                Terrain_SampleSurface(out, pos, &destination);
                break;
            } else if (!xBlocked && !zBlocked) {
                corner.x = (Mod(out->cell, gTerrainWidth) << 8) + 1;
                corner.z = ((Div(out->cell, gTerrainWidth) + 1) << 8) - 1;
                corner.x += extentX;
                corner.z -= extentZ;
                Terrain_SampleSurface(out, pos, &corner);
            } else if (!xBlocked) {
                sub_0821C254(out, pos, &xProbe, kind);
                xProbe.x += extentX;
                xProbe.z += delta->z;
                Terrain_SampleSurface(out, pos, &xProbe);
            } else {
                sub_0821C254(out, pos, &zProbe, kind);
                zProbe.x += delta->x;
                zProbe.z -= extentZ;
                Terrain_SampleSurface(out, pos, &zProbe);
            }
            out->blocked = 1;
            break;
        }
        case 0x12: {
            struct Position xProbe, zProbe;
            u32 xBlocked, zBlocked;
            corner = destination;
            corner.x += extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x -= extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            xProbe = *pos;
            xProbe.x += delta->x + extentX;
            xBlocked = sub_0821BF5C(pos, &xProbe, kind);
            zProbe = *pos;
            zProbe.z += delta->z - extentZ;
            zBlocked = sub_0821BF5C(pos, &zProbe, kind);
            if (xBlocked && zBlocked) {
                Terrain_SampleSurface(out, pos, &destination);
                break;
            } else if (!xBlocked && !zBlocked) {
                corner.x = ((Mod(out->cell, gTerrainWidth) + 1) << 8) - 1;
                corner.z = (Div(out->cell, gTerrainWidth) << 8) + 1;
                corner.x -= extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
            } else if (!xBlocked) {
                sub_0821C254(out, pos, &xProbe, kind);
                xProbe.x -= extentX;
                xProbe.z += delta->z;
                Terrain_SampleSurface(out, pos, &xProbe);
            } else {
                sub_0821C254(out, pos, &zProbe, kind);
                zProbe.x += delta->x;
                zProbe.z = extentZ + zProbe.z;
                Terrain_SampleSurface(out, pos, &zProbe);
            }
            out->blocked = 1;
            break;
        }
        case 0x22: {
            struct Position xProbe, zProbe;
            u32 xBlocked, zBlocked;
            corner = destination;
            corner.x -= extentX;
            corner.z -= extentZ;
            if (sub_0821C254(out, pos, &corner, kind)) {
                corner.x += extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
                out->blocked = 1;
                break;
            }
            xProbe = *pos;
            xProbe.x += delta->x - extentX;
            xBlocked = sub_0821BF5C(pos, &xProbe, kind);
            zProbe = *pos;
            zProbe.z += delta->z - extentZ;
            zBlocked = sub_0821BF5C(pos, &zProbe, kind);
            if (xBlocked && zBlocked) {
                Terrain_SampleSurface(out, pos, &destination);
                break;
            } else if (!xBlocked && !zBlocked) {
                corner.x = (Mod(out->cell, gTerrainWidth) << 8) + 1;
                corner.z = (Div(out->cell, gTerrainWidth) << 8) + 1;
                corner.x += extentX;
                corner.z = extentZ + corner.z;
                Terrain_SampleSurface(out, pos, &corner);
            } else if (!xBlocked) {
                sub_0821C254(out, pos, &xProbe, kind);
                xProbe.x += extentX;
                xProbe.z += delta->z;
                Terrain_SampleSurface(out, pos, &xProbe);
            } else {
                sub_0821C254(out, pos, &zProbe, kind);
                zProbe.x += delta->x;
                zProbe.z = extentZ + zProbe.z;
                Terrain_SampleSurface(out, pos, &zProbe);
            }
            out->blocked = 1;
            break;
        }
    }
}

#include "global.h"
#include "engine.h"

struct TerrainPosition {
    u16 x, y, z, w;
} __attribute__((aligned(4)));
struct SurfaceTrack {
    u8 blocked;
    u8 pad[3];
    u16 prevCell, cell;
};
u32 sub_0821C254(struct SurfaceTrack *, struct TerrainPosition *, struct TerrainPosition *, u32);
void Terrain_SampleSurface(struct SurfaceTrack *, struct TerrainPosition *,
                           struct TerrainPosition *);
u32 sub_0821BF5C(struct TerrainPosition *, struct TerrainPosition *, u8);
s32 Mod(s32, s32);
s32 Div(s32, s32);

static inline s32 TerrainPosition_GetCell(struct TerrainPosition *p)
{
    s32 x = (s16)p->x >> 8, z = (s16)p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

#define PROBE(p)  sub_0821C254(out, pos, (p), flag)
#define SAMPLE(p) Terrain_SampleSurface(out, pos, (p))
#define OFFSET(p, ux, uz)                                                                          \
    {                                                                                              \
        if ((ux) > 0)                                                                              \
            (p).x += stepX;                                                                        \
        else                                                                                       \
            (p).x -= stepX;                                                                        \
        if ((uz) > 0)                                                                              \
            (p).z += stepZ;                                                                        \
        else                                                                                       \
            (p).z -= stepZ;                                                                        \
    }
#define CARDINAL(ux, uz, vx, vz)                                                                   \
    {                                                                                              \
        c = base;                                                                                  \
        OFFSET(c, ux, uz);                                                                         \
        if (PROBE(&c)) {                                                                           \
            OFFSET(c, -(ux), -(uz));                                                               \
            SAMPLE(&c);                                                                            \
            out->blocked = 1;                                                                      \
            break;                                                                                 \
        }                                                                                          \
        c = base;                                                                                  \
        OFFSET(c, vx, vz);                                                                         \
        if (PROBE(&c)) {                                                                           \
            OFFSET(c, -(vx), -(vz));                                                               \
            SAMPLE(&c);                                                                            \
            out->blocked = 1;                                                                      \
            break;                                                                                 \
        }                                                                                          \
        SAMPLE(&base);                                                                             \
        break;                                                                                     \
    }
#define CELL_EDGE(cell, sign) ((sign) > 0 ? (((cell) + 1) << 8) - 1 : ((cell) << 8) + 1)
#define DIAGONAL(ux, uz)                                                                           \
    {                                                                                              \
        struct TerrainPosition qpos, rpos;                                                         \
        u32 s1, s2;                                                                                \
        c = base;                                                                                  \
        OFFSET(c, ux, uz);                                                                         \
        if (PROBE(&c)) {                                                                           \
            OFFSET(c, -(ux), -(uz));                                                               \
            SAMPLE(&c);                                                                            \
            out->blocked = 1;                                                                      \
            break;                                                                                 \
        }                                                                                          \
        qpos = *pos;                                                                               \
        if ((ux) > 0)                                                                              \
            qpos.x += delta->x + stepX;                                                            \
        else                                                                                       \
            qpos.x += delta->x - stepX;                                                            \
        s1 = sub_0821BF5C(pos, &qpos, flag);                                                       \
        rpos = *pos;                                                                               \
        if ((uz) > 0)                                                                              \
            rpos.z += delta->z + stepZ;                                                            \
        else                                                                                       \
            rpos.z += delta->z - stepZ;                                                            \
        s2 = sub_0821BF5C(pos, &rpos, flag);                                                       \
        if (s1 && s2) {                                                                            \
            SAMPLE(&base);                                                                         \
            break;                                                                                 \
        }                                                                                          \
        if (!s1) {                                                                                 \
            if (!s2) {                                                                             \
                c.x = CELL_EDGE(Mod(out->cell, gTerrainWidth), ux);                                \
                c.z = CELL_EDGE(Div(out->cell, gTerrainWidth), uz);                                \
                OFFSET(c, -(ux), -(uz));                                                           \
                SAMPLE(&c);                                                                        \
            } else {                                                                               \
                PROBE(&qpos);                                                                      \
                if ((ux) > 0)                                                                      \
                    qpos.x -= stepX;                                                               \
                else                                                                               \
                    qpos.x += stepX;                                                               \
                qpos.z += delta->z;                                                                \
                SAMPLE(&qpos);                                                                     \
            }                                                                                      \
        } else {                                                                                   \
            PROBE(&rpos);                                                                          \
            rpos.x += delta->x;                                                                    \
            if ((uz) > 0)                                                                          \
                rpos.z -= stepZ;                                                                   \
            else                                                                                   \
                rpos.z += stepZ;                                                                   \
            SAMPLE(&rpos);                                                                         \
        }                                                                                          \
        out->blocked = 1;                                                                          \
        break;                                                                                     \
    }

void sub_0821C8F8(struct SurfaceTrack *out, struct TerrainPosition *pos,
                  struct TerrainPosition *delta, u16 stepX, u16 stepZ, u8 flag)
{
    s32 mode = 0;
    struct TerrainPosition base, c;
    if ((s16)delta->x > 0)
        mode = 0x10;
    else if ((s16)delta->x < 0)
        mode = 0x20;
    if ((s16)delta->z > 0)
        mode |= 1;
    else if ((s16)delta->z < 0)
        mode |= 2;
    out->cell = TerrainPosition_GetCell(pos);
    base.x = pos->x + delta->x;
    base.y = pos->y + delta->y;
    base.z = pos->z + delta->z;
    base.w = 0x10;
    out->blocked = 0;
    switch (mode) {
        case 0x00:
            SAMPLE(&base);
            break;
        case 0x10:
            CARDINAL(1, 1, 1, -1);
        case 0x20:
            CARDINAL(-1, 1, -1, -1);
        case 0x01:
            CARDINAL(1, 1, -1, 1);
        case 0x02:
            CARDINAL(1, -1, -1, -1);
        case 0x11:
            DIAGONAL(1, 1);
        case 0x21:
            DIAGONAL(-1, 1);
        case 0x12:
            DIAGONAL(1, -1);
        case 0x22:
            DIAGONAL(-1, -1);
    }
}

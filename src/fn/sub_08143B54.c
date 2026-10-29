#include "global.h"
#include "engine.h"

// confidence=low: limits the tether target distance and clips its position against terrain.

struct Position {
    s16 x, y, z, pad;
};
struct Actor {
    u8 pad[0x30];
    struct Position position;
};
u8 *TerrainModifiers_FindCellOverride(s32, s32);
u32 TetherActor_GetStatusFlags(void);
struct Position *TetherActor_GetPosition(void);
static inline u8 *Terrain_GetTetherCellProperties(struct Position *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    s32 cell;
    u8 *p;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    p = TerrainModifiers_FindCellOverride(cell, 1);
    if (p)
        p += 4;
    else {
        struct EngineMap *map = gTerrainMap;
        u32 offset = cell * 4 + 12;
        p = map->cells + offset;
    }
    return p;
}
struct TetherTerrainGrid {
    u32 reserved;
    s16 width, height;
};
struct PackedVec {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
extern const s16 gUnk_086149C4[];
s32 Math_Atan2(s32, s32);
u32 Player_TestTetherTarget(void *, void *);
void TetherActor_SetInteractionTarget(void *, u32);
static inline s32 Player_TruncateFixed12(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
static inline s32 Terrain_GetTetherCellIndex(struct Position *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline s32 Terrain_GetTetherHeight(struct Position *position)
{
    u8 *p = Terrain_GetTetherCellProperties(position);
    s32 surface = *p >> 4, height = (*p & 15) << 8;
    switch (surface) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}
static inline s32 Player_GetTetherDirectionOffset(s32 direction)
{
    return Player_TruncateFixed12(70 * direction);
}
struct ActorRef {
    struct Actor *actor;
};
static inline struct ActorRef ActorRef_FromActor(struct Actor *actor)
{
    struct ActorRef ref;
    ref.actor = actor;
    return ref;
}
static inline u16 ActorRef_GetRawZ(struct ActorRef ref)
{
    return ref.actor->position.z;
}
static inline u16 ActorRef_GetRawX(struct ActorRef ref)
{
    return ref.actor->position.x;
}
void Player_ConstrainTetherTarget(struct Actor *actor, s32 dx, s32 dz, s32 radius)
{
    s32 ox = Player_GetTetherDirectionOffset(dx);
    s32 oz = Player_GetTetherDirectionOffset(dz);
    struct Position *target = TetherActor_GetPosition();
    s32 x = (target->x - actor->position.x) - ox;
    s32 z = (target->z - actor->position.z) - oz;
    if (((x * x) + (z * z)) > (radius * radius)) {
        s32 angle = Math_Atan2(x, z);
        struct PackedVec candidate;
        candidate.x = (actor->position.x +
                       Player_TruncateFixed12(gUnk_086149C4[(angle + 64) & 255] * radius)) +
                      ox;
        candidate.z =
            (actor->position.z + Player_TruncateFixed12(gUnk_086149C4[angle & 255] * radius)) + oz;
        candidate.x = ((target->x * 3) + candidate.x) >> 2;
        candidate.z = ((target->z * 3) + candidate.z) >> 2;
        if (!Player_TestTetherTarget(actor, &candidate)) {
            u16 rawX = ActorRef_GetRawX(ActorRef_FromActor(actor));
            s32 cellx = (s16)rawX >> 8;
            s32 cellz = (s16)ActorRef_GetRawZ(ActorRef_FromActor(actor)) >> 8;
            u16 savedX = rawX;
            s32 current;
            s32 next;
            if ((((cellx < 0) || (cellz < 0)) || (((u32)cellx) >= gTerrainWidth)) ||
                (((u32)cellz) >= gTerrainHeight))
                current = 0;
            else
                current = gTerrainMap->rows[cellz] + cellx;
            next = Terrain_GetTetherCellIndex((void *)(&candidate));
            if (current == (next + 1))
                candidate.x = ((((s16)savedX) >> 8) << 8) + 2;
            else if (current == (next - 1))
                candidate.x = (((((s16)savedX) >> 8) + 1) << 8) - 2;
            else {
                struct TetherTerrainGrid *grid = (void *)gTerrainMap->cells;
                s32 width = grid->width;
                if (current == (next + width))
                    candidate.z = ((actor->position.z >> 8) << 8) + 2;
                else if (current == (next - width))
                    candidate.z = (((actor->position.z >> 8) + 1) << 8) - 2;
                else {
                    candidate.x = savedX;
                    candidate.z = actor->position.z;
                }
            }
            if (!TetherActor_GetStatusFlags())
                candidate.y = Terrain_GetTetherHeight((void *)(&candidate));
        } else if (!TetherActor_GetStatusFlags())
            candidate.y = Terrain_GetTetherHeight((void *)(&candidate));
        x = actor->position.x - candidate.x;
        z = actor->position.z - candidate.z;
        angle = (u16)Math_Atan2(x, z);
        TetherActor_SetInteractionTarget(&candidate, ((((u16)angle) + 0x70) >> 5) & 7);
    }
}

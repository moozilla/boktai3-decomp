#include "global.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/terrain/scene_grid.h"

// confidence=low: limits the tether target distance and clips its position against terrain.

u8 *TerrainModifiers_FindCellOverride(s32, s32);
u32 TetherActor_GetStatusFlags(void);
struct ContactPosition *TetherActor_GetPosition(void);
static inline u8 *properties(struct ContactPosition *position)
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
    else
        p = gTerrainMap->cells + 12 + cell * 4;
    return p;
}
struct PackedVec {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
extern s16 gSineTable[];
s32 Math_Atan2(s32, s32);
u32 Player_TestTetherTarget(void *, void *);
void TetherActor_SetInteractionTarget(void *, u32);
static inline s32 scale(s32 v)
{
    s32 result;
    if (v >= 0)
        result = v >> 12;
    else
        result = -((-v) >> 12);
    return result;
}
static inline s32 indexAt(struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline s32 heightAt(struct ContactPosition *position)
{
    u8 *p = properties(position);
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
void Player_ConstrainTetherTarget(struct Player *actor, s32 dx, s32 dz, s32 radius)
{
    s32 ox = scale(70 * dx);
    s32 oz = scale(70 * dz);
    struct ContactPosition *target = TetherActor_GetPosition();
    s32 x = target->x - actor->body.position.x - ox;
    s32 z = target->z - actor->body.position.z - oz;
    if (x * x + z * z > radius * radius) {
        s32 angle = Math_Atan2(x, z);
        struct PackedVec candidate;
        candidate.x = actor->body.position.x + scale(gSineTable[(angle + 64) & 255] * radius) + ox;
        candidate.z = actor->body.position.z + scale(gSineTable[angle & 255] * radius) + oz;
        candidate.x = (target->x * 3 + candidate.x) >> 2;
        candidate.z = (target->z * 3 + candidate.z) >> 2;
        if (!Player_TestTetherTarget(actor, &candidate)) {
            s32 current = indexAt(&actor->body.position);
            s32 next;
            next = indexAt((struct ContactPosition *)&candidate);
            if (current == next + 1)
                candidate.x = ((actor->body.position.x >> 8) << 8) + 2;
            else if (current == next - 1)
                candidate.x = (((actor->body.position.x >> 8) + 1) << 8) - 2;
            else {
                s32 width = SceneGrid_Width();
                if (current == next + width)
                    candidate.z = ((actor->body.position.z >> 8) << 8) + 2;
                else if (current == next - width)
                    candidate.z = (((actor->body.position.z >> 8) + 1) << 8) - 2;
                else {
                    candidate.x = actor->body.position.x;
                    candidate.z = actor->body.position.z;
                }
            }
            if (!TetherActor_GetStatusFlags())
                candidate.y = heightAt((struct ContactPosition *)&candidate);
        } else if (!TetherActor_GetStatusFlags())
            candidate.y = heightAt((struct ContactPosition *)&candidate);
        x = actor->body.position.x - candidate.x;
        z = actor->body.position.z - candidate.z;
        angle = (u16)Math_Atan2(x, z);
        TetherActor_SetInteractionTarget(&candidate, (((u16)angle + 0x70) >> 5) & 7);
    }
}

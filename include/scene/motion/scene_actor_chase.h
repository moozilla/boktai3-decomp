#ifndef GUARD_SCENE_ACTOR_CHASE_H
#define GUARD_SCENE_ACTOR_CHASE_H
/* Shared route, state and terrain operations for pursuit controls. */
#include "global.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/actor/scene_actor_reaction.h"
#include "engine/engine_globals.h"
#include "player/player.h"

void Skeleton_UpdateScriptWaitState(u8 *p);
void SceneActorTerrain_RequestRetreatRoute(struct ChaseActor *);
s32 Mod(s32, s32);
s32 Div(s32, s32);
void Anim_SetDurationScale(void *, u32);
void Anim_SetFrameDurationScale(void *, u32);

struct ChaseTarget {
    u8 unknown0[8];
    u8 index;
    u8 unknown9[3];
    struct ContactPosition position;
};

static inline u8 Chase_TakeArrived(struct ChaseActor *actor)
{
    if (actor->base.stateEntered) {
        actor->base.stateEntered = 0;
        return 1;
    }
    return 0;
}
static inline u8 Chase_Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
static inline void Chase_SetCtl(struct ChaseActor *actor, void *cb, u32 k)
{
    void *callback = cb;
    u32 kind = k;
    actor->base.controlEntered = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = callback;
    actor->base.controlFrame = 0;
    {
        u32 *field = &actor->base.pendingControlFlags;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->base.pendingControl = 0;
}
static inline void Chase_SetState(struct ChaseActor *actor, u32 s, u32 p, u32 b)
{
    u32 behavior = b;
    actor->base.state = s;
    actor->base.phase = p;
    actor->base.behavior = behavior;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}
static inline void Chase_SetBehavior(struct ChaseActor *actor, u32 b)
{
    actor->base.state = 0;
    actor->base.phase = 0;
    actor->base.behavior = b;
    actor->base.stateTimer = 0;
    actor->base.stateEntered = 1;
}
static inline u16 Chase_MotionFlags(struct ChaseActor *actor, u32 mask)
{
    return actor->base.motionFlags & mask;
}
static inline u32 Chase_Bits32(u32 *field, u32 mask)
{
    return *field & mask;
}
static inline s32 Chase_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline s32 Chase_CellAt(struct ContactPosition *position)
{
    return Chase_CellIndex(position->x >> 8, position->z >> 8);
}
static inline u32 Chase_HeightAt(s32 cell, struct ContactPosition *position)
{
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    u32 kind, height;
    if (data)
        data += 4;
    else
        data = gTerrainMap->cells + (cell * 4 + 12);
    kind = *data >> 4;
    height = (*data & 15) << 8;
    if (kind == 1)
        goto slopeZ;
    if (kind == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= *(u8 *)&position->z;
    goto done;
slopeX:
    height -= *(u8 *)&position->x;
done:
    return height;
}
static inline u32 Chase_Height(struct ContactPosition *position)
{
    return Chase_HeightAt(Chase_CellAt(position), position);
}
static inline void Chase_SnapToRoute(struct ContactPosition *p, u8 *route)
{
    p->x = (*(u16 **)(route + 8))[0];
    p->z = (*(u16 **)(route + 8))[1];
    p->y = Chase_Height(p);
}
static inline void Chase_ClearBits(u16 *field, u32 bits)
{
    *field &= ~bits;
}
static inline u8 Chase_TryRoute(struct ChaseActor *actor, void *route,
                                struct ContactPosition *position, struct ContactPosition *target)
{
    s32 result = Nav_IsPositionInMesh(route, position, target);
    if (!result) {
        Chase_ClearBits(&actor->base.motionFlags, 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->base.body.motion, 8);
        return 1;
    }
    Chase_ClearBits(&actor->base.motionFlags, 0x200);
    return 0;
}
static inline void Chase_Delta(struct ContactPosition *out, const struct ContactPosition *from,
                               const struct ContactPosition *to)
{
    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
}
static inline s32 Chase_Scale16(s32 n)
{
    return n >= 0 ? n >> 16 : -((-n) >> 16);
}

struct ChaseFlags40 {
    s16 bits : 16;
};

#endif

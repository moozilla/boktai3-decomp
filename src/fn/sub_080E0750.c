#include "global.h"
#include "scene_actor_terrain.h"
#include "scene_actor_reaction.h"
#include "engine_globals.h"

void sub_0807E334(void *);
s32 Mod(s32, s32);
s32 Div(s32, s32);

struct ChasePlayer {
    u8 unknown0[0x20];
    u32 flags;
    u8 unknown24[0x1C];
    u16 *cell;
};
extern struct ChasePlayer *gPlayers[];

struct ChaseTarget {
    u8 unknown0[8];
    u8 index;
    u8 unknown9[3];
    struct ContactPosition position;
};

struct ChaseRoutePoint {
    s16 x, z;
};
struct ChaseRouteLink {
    u8 unknown0[8];
    struct ChaseRoutePoint *point;
    u8 unknownC[8];
};
struct ChaseSavedControl {
    void *control;
    u8 state, phase, behavior, kind;
};
struct ChaseTurnState {
    u8 direction, savedDirection;
    s8 turnsRemaining;
    u8 unknown3;
};
struct ChaseGroup {
    u8 unknown0[0x40];
    s16 flags;
    u16 field42, timer44, unknown46;
    void *homeControl;
    struct SceneActorRegistryControl control;
    u8 unknown68[0xC];
    struct ChaseRouteLink homeRoute;
    u8 unknown88[4];
    struct ChaseSavedControl saved;
    u8 unknown94[0x162];
    u8 hitReactionLatch;
    u8 unknown1F7[5];
    void *route;
    struct ContactPosition *destination;
    struct ChaseTurnState turn;
    void *contactControl;
    u8 unknown20C[0x10];
    void *turnControl, *routePhaseCallback, *fallback;
};

struct ChaseTracking {
    struct ChaseTarget *target;
};
struct DogRecoveryActor {
    u8 unknown0[0x59];
    u8 direction;
    u8 unknown5A[2];
    struct ContactPosition position, motion;
    u8 unknown6C[0x70];
    struct ChaseTracking tracking;
    u8 unknownE0[0x24];
    u32 word104;
    u8 unknown108[0xC];
    u32 flags114;
    u8 unknown118[0x104];
    void *target;
    u8 unknown220[8];
    void *entryTarget228;
    u8 unknown22C[0x7C];
    u8 state2A8, phase2A9, behavior2AA, unknown2AB;
    u32 counter2AC;
    u8 field2B0, field2B1, field2B2, field2B3;
    u8 unknown2B4, field2B5, unknown2B6[0xC];
    u16 field2C2;
    u8 unknown2C4[4];
    u16 field2C8;
    u8 unknown2CA[2];
    u32 flags2CC, flags2D0;
    u16 flags2D4, flags2D6;
    u32 field2D8, field2DC;
    u8 unknown2E0[0xC];
    struct ContactPosition secondaryMotion;
    u16 terrainCell;
    u8 unknown2F6[0xDE];
    struct ChaseGroup group;
};

static inline struct ChaseGroup *Chase_GroupOf(void *obj)
{
    struct DogRecoveryActor *actor = obj;
    return (void *)&actor->group;
}
static inline u8 Chase_Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
static inline void Chase_InstallControl(void *object, void *callback, u32 kind)
{
    struct DogRecoveryActor *actor = object;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->target = callback;
}

static inline void Chase_ResetMotionControl(void *object)
{
    struct DogRecoveryActor *actor = object;
    actor->field2C8 = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}

static inline void Chase_SetCtl(void *object, void *callback, u32 kind)
{
    struct DogRecoveryActor *actor = object;
    Chase_InstallControl(actor, callback, kind);
    Chase_ResetMotionControl(actor);
}

static inline void Chase_SelectState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct DogRecoveryActor *actor = object;
    actor->state2A8 = state;
    actor->phase2A9 = phase;
    actor->behavior2AA = behavior;
}

static inline void Chase_ResetStateEntry(void *object)
{
    struct DogRecoveryActor *actor = object;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}

static inline void Chase_SetState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct DogRecoveryActor *actor = object;
    Chase_SelectState(actor, state, phase, behavior);
    Chase_ResetStateEntry(actor);
}

static inline void Chase_SetPhase(void *object, u32 phase, u32 behavior)
{
    struct DogRecoveryActor *actor = object;
    Chase_SelectState(actor, 0, phase, behavior);
    Chase_ResetStateEntry(actor);
}

static inline void Chase_SetBehavior(void *object, u32 behavior)
{
    struct DogRecoveryActor *actor = object;
    Chase_SetPhase(actor, 0, behavior);
}

static inline u16 *Chase_MotionFlagsOf(struct DogRecoveryActor *actor)
{
    return &actor->flags2D4;
}
static inline u16 Chase_ReadMotionFlags(void *object)
{
    struct DogRecoveryActor *actor = object;
    return *Chase_MotionFlagsOf(actor);
}
static inline u16 Chase_MotionFlags(void *object, u32 mask)
{
    struct DogRecoveryActor *actor = object;
    u16 value = Chase_ReadMotionFlags(actor);
    return value & mask;
}
static inline u8 Chase_TestField(u16 *field, u32 mask)
{
    if (*field & mask)
        return 1;
    return 0;
}
static inline u32 Chase_Bits32(u32 *field, u32 mask)
{
    return *field & mask;
}
static inline struct EngineMap *Chase_CurrentMap(void)
{
    return gTerrainMap;
}
static inline u32 Chase_MapRowStart(const struct EngineMap *map, s32 row)
{
    return map->rows[row];
}
static inline s32 Chase_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return Chase_MapRowStart(Chase_CurrentMap(), z) + x;
}
static inline s32 Chase_CellAt(struct ContactPosition *position)
{
    return Chase_CellIndex(position->x >> 8, position->z >> 8);
}
struct ChaseTerrainCell {
    u8 attributes;
    u8 tile;
    u16 flags;
};
struct ChaseTerrainGrid {
    u32 field0;
    s16 width, height;
    s16 originX, originZ;
    struct ChaseTerrainCell cells[1];
};
struct ChaseTerrainOverride {
    u16 flags;
    u16 index;
    struct ChaseTerrainCell properties;
};
static inline struct ChaseTerrainCell *Chase_MapCell(struct EngineMap *map, s32 cell)
{
    return &((struct ChaseTerrainGrid *)map->cells)->cells[cell];
}
static inline struct ChaseTerrainCell *Chase_CellProperties(s32 cell)
{
    struct ChaseTerrainOverride *override = (void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        return &override->properties;
    return Chase_MapCell(Chase_CurrentMap(), cell);
}
static inline u8 Chase_CoordinateFraction(s32 coordinate)
{
    return coordinate;
}
static inline u32 Chase_HeightAt(s32 cell, struct ContactPosition *position)
{
    struct ChaseTerrainCell *data = Chase_CellProperties(cell);
    u32 kind, height;
    kind = data->attributes >> 4;
    height = (data->attributes & 15) << 8;
    if (kind == 1)
        goto slopeZ;
    if (kind == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= Chase_CoordinateFraction(position->z);
    goto done;
slopeX:
    height -= Chase_CoordinateFraction(position->x);
done:
    return height;
}
static inline u32 Chase_Height(struct ContactPosition *position)
{
    return Chase_HeightAt(Chase_CellAt(position), position);
}
static inline void Chase_SnapToRoute(struct ContactPosition *p, struct ChaseRouteLink *route)
{
    p->x = route->point->x;
    p->z = route->point->z;
    p->y = Chase_Height(p);
}
static inline void Chase_ClearBits(u16 *field, u32 bits)
{
    u32 mask = ~bits;
    *field = mask & *field;
}
static inline u8 Chase_TryRoute(struct DogRecoveryActor *actor, void *route,
                                struct ContactPosition *position, struct ContactPosition *target)
{
    s32 result = Nav_IsPositionInMesh(route, position, target);
    if (!result) {
        Chase_ClearBits(&actor->flags2D4, 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->motion, 8);
        return 1;
    }
    Chase_ClearBits(&actor->flags2D4, 0x200);
    return 0;
}

static inline void *Chase_CurrentControl(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->target;
}
static inline u8 Chase_ControlKind(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->field2B5;
}
static inline u8 Chase_CurrentState(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->state2A8;
}
static inline u8 Chase_CurrentPhase(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->phase2A9;
}
static inline u8 Chase_CurrentBehavior(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->behavior2AA;
}
static inline void Chase_SavePacket(void *p, void *object)
{
    struct DogRecoveryActor *actor = object;
    struct ChaseSavedControl *packet = p;
    packet->control = Chase_CurrentControl(actor);
    packet->kind = Chase_ControlKind(actor);
    packet->state = Chase_CurrentState(actor);
    packet->phase = Chase_CurrentPhase(actor);
    packet->behavior = Chase_CurrentBehavior(actor);
}
struct ChaseRandomTableView {
    const u16 *samples;
};
#define Chase_NextSample(table_, seed_, wrap_, bits_)                                              \
    ({                                                                                             \
        const struct ChaseRandomTableView *table_view_ = (table_);                                 \
        const u16 *samples_ = table_view_->samples;                                                \
        u32 *cursor_ = (seed_);                                                                    \
        u32 wrap_mask_ = (wrap_);                                                                  \
        u32 result_mask_ = (bits_);                                                                \
        u32 index_ = (*cursor_ + 1) & wrap_mask_;                                                  \
        u32 sample_;                                                                               \
        *cursor_ = index_;                                                                         \
        sample_ = samples_[index_];                                                                \
        sample_ &= result_mask_;                                                                   \
        sample_;                                                                                   \
    })
static inline u32 Chase_RandomDirectionExcept(u32 current, const u16 *randomSamples)
{
    s32 tries;
    struct ChaseRandomTableView table = {randomSamples};
    for (tries = 0; tries < 4; tries++) {
        u32 direction = Chase_NextSample(&table, &gRandomIndex, 1023, 3) << 6;
        if (direction != current)
            return direction;
    }
    return current;
}

static inline void Chase_BeginTurn(void *obj, u8 saved, const u16 *randomSamples)
{
    struct DogRecoveryActor *actor = obj;
    struct ChaseGroup *group = Chase_GroupOf(obj);
    if (!Chase_MotionFlags(actor, 0x400) && !Chase_TestField((u16 *)&group->flags, 4)) {
        group->turn.direction = Chase_RandomDirectionExcept(actor->direction, randomSamples);
        Chase_SavePacket(&group->saved, actor);
        group->turn.savedDirection = saved;
        Chase_SetCtl(actor, group->turnControl, 0x1B);
        Chase_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

static inline void Chase_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, *(s16 *)(gTerrainMap->cells + 4));
    s32 z = Div(cell, *(s16 *)(gTerrainMap->cells + 4));
    u8 *data;
    position->x = (x << 8) + 0x80;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else
        data = gTerrainMap->cells + (cell * 4 + 12);
    position->y = (*data & 15) << 8;
    position->z = (z << 8) + 0x80;
}

static inline s32 Chase_PlayerSlot(struct ChaseTarget *target)
{
    if (target->index <= 3)
        return target->index;
    return -1;
}

static inline u8 Chase_Arrive(void *obj)
{
    struct ContactPosition target;
    const u16 *randomSamples = gRandomTable;
    struct DogRecoveryActor *actor = obj;
    struct ChaseGroup *group = Chase_GroupOf(obj);
    struct ChaseTracking *tracking = &actor->tracking;
    s32 cell;
    s32 player;
    Chase_SnapToRoute(group->destination, &group->homeRoute);
    if (Chase_Test(gEngineFlags, 0x4800)) {
        struct ChaseTarget *t = tracking->target;
        if (!t)
            goto invoke;
        player = Chase_PlayerSlot(t);
        if (player < 0)
            goto invoke;
        cell = gPlayers[player]->cell[3];
    } else {
        struct ChaseTarget *t = tracking->target;
        cell = Chase_CellIndex(t->position.x >> 8, t->position.z >> 8);
        player = 0;
    }
    if (cell != actor->terrainCell && !Chase_Bits32(&gPlayers[player]->flags, 0x20000))
        goto reroute;
    if (Chase_MotionFlags(actor, 0x400))
        return 0;
    {
        u32 bits = 4;
        group->flags &= ~bits;
    }
    if (Chase_MotionFlags(actor, 0x80)) {
        Chase_SetCtl(actor, group->homeControl, 0x1A);
        Chase_SetBehavior(actor, 12);
    } else {
        Chase_SetCtl(actor, actor->entryTarget228, 1);
        Chase_SetBehavior(actor, 5);
        Chase_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y =
            Chase_HeightAt(Chase_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->direction;
        Chase_BeginTurn(obj, saved, randomSamples);
    }
    sub_0807E334(obj);
    actor->field2C2 = 0x20;
    return 0;
reroute: {
    Chase_CellCenter(cell, &target);
    if (Chase_TryRoute(obj, group->route, &actor->position, &target))
        goto success;
}
invoke:
    Callback_InvokeActor(actor, group->fallback);
    return 0;
success:
    return 1;
}

struct DogRecoveryPosition {
    u8 unknown0[0x310];
    struct ContactPosition target;
    struct ContactPosition current;
};
struct DogRecoveryBody {
    u8 unknown0[0x40];
    u16 flags;
    u8 unknown42[6];
    void *homeControl;
    u8 unknown4C[0x1B0];
    void *mesh;
    struct ContactPosition *destination;
    u8 nextDirection, savedDirection, turnMode, unknown207;
    u8 unknown208[0x14];
    void *resumeControl;
    u8 unknown220[4];
    void *fallbackControl;
};
extern u8 *gUnknown_02000580[];

#define DogRecovery_WithBodyBits(field_, bits_)                                                    \
    ({                                                                                             \
        u16 *field_value_ = (field_);                                                              \
        u16 bits_value_ = (bits_);                                                                 \
        (u16)(bits_value_ | *field_value_);                                                        \
    })
static inline u8 DogRecovery_RetryTarget(struct DogRecoveryActor *actor,
                                         struct DogRecoveryBody *body)
{
    return Chase_TryRoute(actor, body->mesh, &actor->position, &actor->tracking.target->position);
}
static inline s32 DogRecovery_Shift(s32 value, u32 shift)
{
    if (value >= 0)
        return value >> shift;
    return -((-value) >> shift);
}
static inline void DogRecovery_SetBits(u32 bits, u32 *field)
{
    *field |= bits;
}
static inline void DogRecovery_PrepareMotion(void *object)
{
    struct DogRecoveryActor *actor = object;
    u32 bits = 0x20;
    u16 *field = &actor->flags2D4;
    bits |= *field;
    bits &= ~0x100;
    *field = bits;
}
static inline s32 DogRecovery_SecondaryX(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->secondaryMotion.x;
}
static inline s32 DogRecovery_SecondaryZ(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->secondaryMotion.z;
}
static inline void DogRecovery_SetCollisionFlags(void *object, u32 bits)
{
    struct DogRecoveryActor *actor = object;
    actor->flags2D0 = bits | actor->flags2D0;
}
static inline s32 DogRecovery_AxisDelta(void *object, u32 axis, s16 **out)
{
    struct DogRecoveryActor *actor = object;
    s32 source = ((s16 *)&((struct DogRecoveryPosition *)actor)->target)[axis];
    s16 *current = &((s16 *)&((struct DogRecoveryPosition *)actor)->current)[axis];
    s32 value = source - *current;
    *out = current;
    return DogRecovery_Shift(value, 2);
}
static inline void DogRecovery_ClearMotionFlags(void *object, u32 bits)
{
    struct DogRecoveryActor *actor = object;
    u16 *field = &actor->flags2D4;
    u32 mask = ~bits;
    *field = mask & *field;
}
static inline void DogRecovery_SetReactionFlags(void *object, u32 bits)
{
    struct DogRecoveryActor *actor = object;
    u32 mask = bits;
    u16 *field = &actor->flags2D6;
    mask |= *field;
    *field = mask;
}
static inline s32 DogRecovery_ClampStep(s32 value, s32 center, s32 radius)
{
    s32 upper = center + radius;
    s32 lower;
    if (value > upper)
        return upper;
    lower = center - radius;
    if (value < lower)
        return lower;
    return value;
}
static inline u8 DogRecovery_Step(struct DogRecoveryActor *actor)
{
    s16 *currentX, *currentZ;
    s32 dx = DogRecovery_AxisDelta(actor, 0, &currentX);
    s32 dz = DogRecovery_AxisDelta(actor, 2, &currentZ);
    dx = DogRecovery_ClampStep(dx, 0, 200);
    dz = DogRecovery_ClampStep(dz, 0, 200);
    actor->motion.x += dx;
    actor->motion.z += dz;
    *currentX += dx;
    *currentZ += dz;
    if (!dx && !dz)
        return 1;
    return 0;
}

static inline u8 DogRecovery_TakePrepared(void *object)
{
    struct DogRecoveryActor *actor = object;
    return SceneActorReaction_TakePrepared((void *)actor);
}
static inline u8 DogRecovery_AnimationComplete(void *object)
{
    struct DogRecoveryActor *actor = object;
    return actor->field2B3;
}
void sub_080E0750(struct DogRecoveryActor *actor)
{
    if (DogRecovery_TakePrepared(actor)) {
        actor->secondaryMotion.x = DogRecovery_Shift(DogRecovery_SecondaryX(actor), 2);
        actor->secondaryMotion.z = DogRecovery_Shift(DogRecovery_SecondaryZ(actor), 2);
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 3);
        DogRecovery_PrepareMotion(actor);
    }
    DogRecovery_SetCollisionFlags(actor, 0x10000);
    if (DogRecovery_Step(actor) && DogRecovery_AnimationComplete(actor)) {
        struct DogRecoveryBody *body = (void *)&actor->group;
        actor->field2B0 = 1;
        DogRecovery_ClearMotionFlags(actor, 0x20);
        if (actor->field2DC & 0x80000) {
            DogRecovery_SetReactionFlags(actor, 2);
            return;
        }
        if (Chase_MotionFlags(actor, 0x80)) {
            actor->flags2CC |= 0x80;
            actor->tracking.target = (void *)(gUnknown_02000580[0] + 0x24);
            if (!Chase_Arrive(actor)) {
                if (!DogRecovery_RetryTarget(actor, body)) {
                    Callback_InvokeActor(actor, body->fallbackControl);
                    return;
                }
            }
            body->flags = DogRecovery_WithBodyBits(&body->flags, 4);
            Chase_SetCtl(actor, body->homeControl, 0x1A);
            Chase_SetBehavior(actor, 12);
        } else {
            actor->tracking.target = (void *)(gUnknown_02000580[0] + 0x24);
            DogRecovery_SetBits(0x10, &actor->flags2CC);
            body->destination->pad = 0;
            if (!Chase_Arrive(actor)) {
                if (!DogRecovery_RetryTarget(actor, body)) {
                    Callback_InvokeActor(actor, body->fallbackControl);
                    return;
                }
            }
            Chase_SetCtl(actor, actor->entryTarget228, 1);
            Chase_SetBehavior(actor, 7);
            actor->field2C2 = 0x10;
        }
    } else {
        DogRecovery_SetBits(0x2000, &actor->flags2CC);
    }
}

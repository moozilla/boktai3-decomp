#include "global.h"
#include "scene_actor_terrain.h"
#include "scene_actor_reaction.h"
#include "engine_globals.h"

extern const u16 gUnk_0203B400[];

void sub_0807E334(void *);

static inline u8 Chase_TakeArrived(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2B1) {
        actor->field2B1 = 0;
        return 1;
    }
    return 0;
}

static inline void Chase_SetCtl(struct SceneActorRegistryResetView *actor, void *cb, u32 k)
{
    void *callback = cb;
    u32 kind = k;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->target = callback;
    actor->field2C8 = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}
static inline void Chase_SetState(struct SceneActorRegistryResetView *actor, u32 s, u32 p, u32 b)
{
    u32 behavior = b;
    actor->state2A8 = s;
    actor->phase2A9 = p;
    actor->behavior2AA = behavior;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}

static inline u32 Chase_MotionFlags(struct SceneActorRegistryResetView *actor, u32 mask)
{
    return actor->flags2D4 & mask;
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
struct VornRoutePoints {
    u8 unknown0[8];
    u16 *points;
};

static inline void Chase_SnapToRoute(struct ContactPosition *p, struct VornRoutePoints *route)
{
    p->x = route->points[0];
    p->z = route->points[1];
    p->y = Chase_Height(p);
}

static inline void Chase_ClearBits(u16 *field, u32 bits)
{
    *field &= ~bits;
}

u8 sub_0812F3CC(void *);
void SceneActorAttachment_ReplaceResponseSlot(void *, s32, s32, u8);

struct VornChaseGroup {
    u8 unknown0[0x48];
    void *control;
    u8 unknown4C[0x28];
    struct VornRoutePoints route;
    u8 unknown80[0xC];
    struct SceneActorReactionCommand command;
    u8 unknownA0[0x15C];
    void *mesh;
    struct ContactPosition *destination;
};
static inline u8 Vorn_TryRouteWithFlag(struct SceneActorRegistryResetView *actor, void *mesh,
                                       struct ContactPosition *position,
                                       struct ContactPosition *destination, u32 routeFlag)
{
    s32 result = Nav_IsPositionInMesh(mesh, position, destination);
    if (!result) {
        Chase_ClearBits(&actor->flags2D4, routeFlag);
        return 0;
    }
    result = Terrain_ApplyBlocked(mesh, position, destination);
    if (result) {
        if (result != 2)
            Memory_Clear(&actor->motion, 8);
        return 1;
    }
    Chase_ClearBits(&actor->flags2D4, routeFlag);
    return 0;
}
#define Vorn_TryDestination(actor_, group_, flag_)                                                 \
    ({                                                                                             \
        struct SceneActorRegistryResetView *routeActor = (actor_);                                 \
        struct VornChaseGroup *routeGroup = (group_);                                              \
        void *routeMesh = routeGroup->mesh;                                                        \
        struct ContactPosition *routePosition = &routeActor->position;                             \
        struct ContactPosition *routeDestination = routeGroup->destination;                        \
        Vorn_TryRouteWithFlag(routeActor, routeMesh, routePosition, routeDestination, (flag_));    \
    })

struct VornRouteTarget {
    u8 unknown0[8];
    u8 playerIndex;
    u8 unknown9[3];
    struct ContactPosition position;
};

struct VornRoutePlayerCell {
    u16 unknown0[3];
    u16 index;
};
struct VornRoutePlayer {
    u8 unknown0[0x20];
    u32 flags;
    struct VornRouteTarget target;
    u8 unknown38[8];
    struct VornRoutePlayerCell *cell;
};

extern struct VornRoutePlayer *gUnknown_02000580[];

struct VornRouteBody {
    u8 unknown0[0x624];
    u8 responseCount;
    u8 unknown625[3];
    u32 flags628;
    u8 unknown62C[0x54];
    s16 routeDelay;
    u8 unknown682[0x2A];
    u16 shakeStrength, shakeTimer;
};

struct VornRouteRoutePoint {
    s16 x, z;
};
struct VornRouteRouteLink {
    u8 unknown0[8];
    struct VornRouteRoutePoint *point;
    u8 unknownC[8];
};
struct VornRouteSavedControl {
    void *control;
    u8 state, phase, behavior, kind;
};
struct VornRouteTurnState {
    u8 direction, savedDirection;
    s8 turnsRemaining;
    u8 unknown3;
};
struct VornRouteGroup {
    u8 unknown0[0x40];
    s16 flags;
    u16 field42, timer44, unknown46;
    void *homeControl;
    struct SceneActorRegistryControl control;
    u8 unknown68[0xC];
    struct VornRouteRouteLink homeRoute;
    u8 unknown88[4];
    struct VornRouteSavedControl saved;
    u8 unknown94[0x162];
    u8 hitReactionLatch;
    u8 unknown1F7[5];
    void *route;
    struct ContactPosition *destination;
    struct VornRouteTurnState turn;
    void *contactControl;
    u8 unknown20C[0x10];
    void *turnControl, *routePhaseCallback, *fallback;
};

struct VornRouteTracking {
    struct VornRouteTarget *target;
    struct ContactPosition destination;
    u8 unknownC, heading, unknownE, flags;
};

struct VornRouteActor {
    void *object;
    void *drawable;
    u8 drawableKind;
    u8 unknown9[0x47];
    u32 id;
    u8 unknown54[5];
    u8 direction;
    u8 unknown5A[0x2];
    struct ContactPosition position;
    struct ContactPosition motion;
    u8 unknown6C[0xC];
    void *currentRoute;
    u8 unknown7C[0x1C];
    u8 category;
    u8 unknown99[0x3];
    s16 health;
    u8 unknown9E[0xA];
    s16 heightA8;
    u16 chargeHeightAA;
    u8 unknownAC[4];
    s16 defaultHealth;
    u8 unknownB2[2];
    u16 fieldB4;
    u16 fieldB6;
    u16 fieldB8;
    u8 unknownBA[2];
    u16 fieldBC;
    u16 fieldBE;
    u16 fieldC0;
    u8 unknownC2[2];
    u16 fieldC4, fieldC6;
    u16 fieldC8;
    u8 unknownCA[2];
    u32 fieldCC;
    u32 wordD0;
    u32 wordD4;
    u8 unknownD8[4];
    struct VornRouteTracking tracking;
    u8 unknownEC[4];
    u32 distanceF0, rangeF4;
    u32 distanceLimitF8; /* 080E8200: compared unsigned with distanceF0. */
    u8 unknownFC[8];
    u32 word104;
    u32 word108, word10C, word110;
    u32 flags114;
    u32 defaultFlags2CC, defaultFlags2D0;
    u8 direction120;
    u8 defaultState, defaultPhase, defaultBehavior;
    const void *defaultControl;
    u8 defaultField2B5, unknown129[3];
    u16 defaultField2EA, defaultFlags2C0;
    u32 flags130;
    struct ContactCollider colliderA;
    struct ContactCollider colliderB;
    u8 unknown1DC[0x2];
    u16 paletteBank;
    u16 basePaletteBank;
    u8 unknown1E2[0x4];
    u16 paletteOffset;
    u16 field1E8;
    u16 field1EA;
    u8 unknown1EC[0x30];
    void *control;
    u8 unknown220[4];
    void *entryTarget224;
    void *idleControl;
    void *savedTarget;
    void *chargeControl;
    u8 unknown234[0x14];
    void *callback248;
    u8 unknown24C[0x20];
    void *update26C;
    void *update270;
    u8 unknown274[8];
    void **callbacks27C, **callbacks280, **callbacks284;
    void **alternateBehaviorCallbacks; /* +0x288: indexed by behavior2AA. */
    void **behaviorCallbacks;          /* +0x28C: indexed by behavior2AA. */
    void **callbacks290, **callbacks294;
    void **phaseCallbacks; /* +0x298: indexed by phase2A9. */
    void **callbacks29C, **callbacks2A0;
    u8 unknown2A4[4];
    u8 state2A8, phase2A9, behavior2AA, unknown2AB;
    u32 counter2AC;
    u8 field2B0, field2B1, field2B2, field2B3;
    u8 enabled, field2B5, impactDirection, unknown2B7;
    u16 animationTimer;
    u8 unknown2BA[4];
    u16 groundHeight2BE;
    u16 flags2C0, reactionTimer;
    u32 profileMode;
    u16 field2C8;
    u16 field2CA;
    u32 actorFlags;
    u32 collisionFlags;
    u16 motionFlags;
    u16 flags2D6;
    u32 reactionFlags, chargeFlags, field2E0;
    u16 reactionSoundVariant;
    u16 impactFlags;
    u8 unknown2E8[2];
    u16 field2EA;
    struct ContactPosition secondaryMotion;
    u16 terrainCell;
    u8 unknown2F6[0xE];
    u32 field304;
    u32 profileId;
    u32 unknown30C;
    struct ContactPosition reactionStart, reactionEnd;
    u8 unknown320[0xAC];
    u8 field3CC, unknown3CD[3];
    struct VornRouteBody *body;
    struct VornRouteGroup group;
};

static inline struct VornRouteGroup *VornRoute_GroupOf(void *object)
{
    struct VornRouteActor *actor = object;
    return &actor->group;
}

static inline u8 VornRoute_Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

static inline u8 VornRoute_TestField(u16 *field, u32 mask)
{
    if (*field & mask)
        return 1;
    return 0;
}

static inline u16 VornRoute_ReadMotionFlags(void *object)
{
    struct VornRouteActor *actor = object;
    return actor->motionFlags;
}
static inline u16 VornRoute_MotionFlags(void *object, u32 mask)
{
    struct VornRouteActor *actor = object;
    u16 value = VornRoute_ReadMotionFlags(actor);
    return value & mask;
}

static inline u32 VornRoute_Bits32(u32 *field, u32 mask)
{
    return *field & mask;
}

static inline void VornRoute_InstallControl(void *object, void *callback, u32 kind)
{
    struct VornRouteActor *actor = object;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->control = callback;
}

static inline void VornRoute_ResetMotionControl(void *object)
{
    struct VornRouteActor *actor = object;
    actor->field2C8 = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}

static inline void VornRoute_SetControl(void *object, void *callback, u32 kind)
{
    struct VornRouteActor *actor = object;
    VornRoute_InstallControl(actor, callback, kind);
    VornRoute_ResetMotionControl(actor);
}

static inline void VornRoute_SelectState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct VornRouteActor *actor = object;
    actor->state2A8 = state;
    actor->phase2A9 = phase;
    actor->behavior2AA = behavior;
}

static inline void VornRoute_ResetStateEntry(void *object)
{
    struct VornRouteActor *actor = object;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}

static inline void VornRoute_SetState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct VornRouteActor *actor = object;
    VornRoute_SelectState(actor, state, phase, behavior);
    VornRoute_ResetStateEntry(actor);
}

static inline void VornRoute_SetPhase(void *object, u32 phase, u32 behavior)
{
    struct VornRouteActor *actor = object;
    VornRoute_SelectState(actor, 0, phase, behavior);
    VornRoute_ResetStateEntry(actor);
}

static inline void VornRoute_SetBehavior(void *object, u32 behavior)
{
    struct VornRouteActor *actor = object;
    VornRoute_SetPhase(actor, 0, behavior);
}

static inline struct EngineMap *VornRoute_CurrentMap(void)
{
    return gTerrainMap;
}
struct VornRouteTerrainCell {
    u8 attributes;
    u8 tile;
    u16 flags;
};
struct VornRouteTerrainGrid {
    u32 field0;
    s16 width, height;
    s16 originX, originZ;
    struct VornRouteTerrainCell cells[1];
};
struct VornRouteTerrainOverride {
    u16 flags;
    u16 index;
    struct VornRouteTerrainCell properties;
};
static inline struct VornRouteTerrainCell *VornRoute_MapCell(struct EngineMap *map, s32 cell)
{
    return &((struct VornRouteTerrainGrid *)map->cells)->cells[cell];
}
static inline struct VornRouteTerrainCell *VornRoute_CellProperties(s32 cell)
{
    struct VornRouteTerrainOverride *override = (void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        return &override->properties;
    return VornRoute_MapCell(VornRoute_CurrentMap(), cell);
}
static inline u8 VornRoute_CoordinateFraction(s16 coordinate)
{
    return coordinate;
}
static inline u32 VornRoute_MapRowStart(const struct EngineMap *map, s32 row)
{
    return map->rows[row];
}
static inline s32 VornRoute_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return VornRoute_MapRowStart(VornRoute_CurrentMap(), z) + x;
}

static inline s32 VornRoute_CellAt(struct ContactPosition *position)
{
    return VornRoute_CellIndex(position->x >> 8, position->z >> 8);
}

static inline u32 VornRoute_HeightAt(s32 cell, struct ContactPosition *position)
{
    struct VornRouteTerrainCell *data = VornRoute_CellProperties(cell);
    u32 kind, height;
    kind = data->attributes >> 4;
    height = (data->attributes & 15) << 8;
    switch (kind) {
        case 1:
            height -= VornRoute_CoordinateFraction(position->z);
            break;
        case 2:
            height -= VornRoute_CoordinateFraction(position->x);
            break;
    }
    return height;
}

static inline u32 VornRoute_Height(struct ContactPosition *position)
{
    return VornRoute_HeightAt(VornRoute_CellAt(position), position);
}

static inline void VornRoute_SnapToRoute(struct ContactPosition *position,
                                         struct VornRouteRouteLink *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = VornRoute_Height(position);
}

static inline void VornRoute_ClearBits(u16 *field, u32 bits)
{
    *field &= ~bits;
}

static inline u16 *VornRoute_MotionFlagsOf(struct VornRouteActor *actor)
{
    return &actor->motionFlags;
}

static inline struct ContactPosition *VornRoute_MotionOf(struct VornRouteActor *actor)
{
    return &actor->motion;
}

static inline u8 VornRoute_TryRoute(struct VornRouteActor *actor, void *route,
                                    struct ContactPosition *position,
                                    struct ContactPosition *target)
{
    s32 result = Nav_IsPositionInMesh(route, position, target);
    if (!result) {
        VornRoute_ClearBits(VornRoute_MotionFlagsOf(actor), 0x200);
        return 0;
    }
    result = Terrain_ApplyBlocked(route, position, target);
    if (result) {
        if (result != 2)
            Memory_Clear(VornRoute_MotionOf(actor), 8);
        return 1;
    }
    VornRoute_ClearBits(VornRoute_MotionFlagsOf(actor), 0x200);
    return 0;
}

static inline void *VornRoute_CurrentControl(void *object)
{
    struct VornRouteActor *actor = object;
    return actor->control;
}

static inline u8 VornRoute_ControlKind(struct VornRouteActor *actor)
{
    return actor->field2B5;
}

static inline u8 VornRoute_CurrentState(struct VornRouteActor *actor)
{
    return actor->state2A8;
}

static inline u8 VornRoute_CurrentPhase(struct VornRouteActor *actor)
{
    return actor->phase2A9;
}

static inline u8 VornRoute_CurrentBehavior(struct VornRouteActor *actor)
{
    return actor->behavior2AA;
}

static inline void VornRoute_SaveControl(void *p, void *object)
{
    struct VornRouteActor *actor = object;
    struct VornRouteSavedControl *packet = p;
    packet->control = VornRoute_CurrentControl(actor);
    packet->kind = VornRoute_ControlKind(actor);
    packet->state = VornRoute_CurrentState(actor);
    packet->phase = VornRoute_CurrentPhase(actor);
    packet->behavior = VornRoute_CurrentBehavior(actor);
}

struct VornRouteRandomTable {
    const u16 *samples;
};
#define VornRoute_NextSample(table_, seed_, wrap_, bits_)                                          \
    ({                                                                                             \
        const struct VornRouteRandomTable *table_view_ = (table_);                                 \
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
static inline u32 VornRoute_RandomDirectionExcept(u32 current, const u16 *randomSamples)
{
    s32 tries;
    struct VornRouteRandomTable table = {randomSamples};
    for (tries = 0; tries < 4; tries++) {
        u32 direction = VornRoute_NextSample(&table, &gRandomIndex, 1023, 3) << 6;
        if (direction != current)
            return direction;
    }
    return current;
}

static inline void VornRoute_BeginTurn(void *obj, u32 saved, const u16 *randomSamples)
{
    struct VornRouteActor *actor = obj;
    struct VornRouteGroup *group = VornRoute_GroupOf(obj);
    if (!VornRoute_MotionFlags(actor, 0x400) && !VornRoute_TestField((u16 *)&group->flags, 4)) {
        group->turn.direction = VornRoute_RandomDirectionExcept(actor->direction, randomSamples);
        VornRoute_SaveControl(&group->saved, actor);
        group->turn.savedDirection = saved;
        VornRoute_SetControl(actor, group->turnControl, 0x1B);
        VornRoute_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

static inline s16 VornRoute_MapWidth(struct EngineMap *map)
{
    return ((struct VornRouteTerrainGrid *)map->cells)->width;
}
static inline s16 VornRoute_TerrainLevelHeight(u32 level)
{
    return level << 8;
}
#define VornRoute_CellCenterCoordinate(coordinate_)                                                \
    ({                                                                                             \
        s32 grid_coordinate_ = (coordinate_);                                                      \
        (s16)(((u32)grid_coordinate_ << 8) + 0x80);                                                \
    })

static inline void VornRoute_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, VornRoute_MapWidth(VornRoute_CurrentMap()));
    s32 z = Div(cell, VornRoute_MapWidth(VornRoute_CurrentMap()));
    position->x = VornRoute_CellCenterCoordinate(x);
    {
        u32 attributes = VornRoute_CellProperties(cell)->attributes;
        u32 height = 15;
        height &= attributes;
        position->y = VornRoute_TerrainLevelHeight(height);
    }
    position->z = VornRoute_CellCenterCoordinate(z);
}

static inline s32 VornRoute_PlayerSlot(struct VornRouteTarget *target)
{
    if (target->playerIndex <= 3)
        return target->playerIndex;
    return -1;
}
/* A successful cell-center reroute returns one. Other paths leave the
 * caller to try the separate partner-position route. */
static inline u8 VornRoute_Arrive(void *obj)
{
    struct ContactPosition target;
    struct VornRouteActor *actor = obj;
    struct VornRouteGroup *group = VornRoute_GroupOf(obj);
    struct VornRouteTracking *tracking = &actor->tracking;
    s32 cell, player;
    const u16 *randomSamples = gUnk_0203B400;
    void **callback;
    VornRoute_SnapToRoute(group->destination, &group->homeRoute);
    if (VornRoute_Test(gEngineFlags, 0x4800)) {
        struct VornRouteTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = VornRoute_PlayerSlot(t);
        if (player < 0) {
        invalid_target:
            callback = &group->fallback;
            goto invoke;
        }
        cell = ((struct VornRoutePlayer *)gUnknown_02000580[player])->cell->index;
    } else {
        struct VornRouteTarget *t = tracking->target;
        cell = VornRoute_CellIndex(t->position.x >> 8, t->position.z >> 8);
        player = 0;
    }
    if (cell != actor->terrainCell &&
        !VornRoute_Bits32(&((struct VornRoutePlayer *)gUnknown_02000580[player])->flags, 0x20000))
        goto reroute;
    if (VornRoute_MotionFlags(actor, 0x400))
        return 0;
    {
        u32 bits = 4;
        group->flags &= ~bits;
    }
    if (VornRoute_MotionFlags(actor, 0x80)) {
        VornRoute_SetControl(actor, group->homeControl, 0x1A);
        VornRoute_SetBehavior(actor, 12);
    } else {
        VornRoute_SetControl(actor, actor->idleControl, 1);
        VornRoute_SetBehavior(actor, 5);
        VornRoute_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y =
            VornRoute_HeightAt(VornRoute_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->direction;
        VornRoute_BeginTurn(obj, saved, randomSamples);
    }
    sub_0807E334(obj);
    actor->reactionTimer = 0x20;
    return 0;
reroute: {
    VornRoute_CellCenter(cell, &target);
    if (VornRoute_TryRoute(obj, group->route, &actor->position, &target))
        goto success;
}
    callback = &group->fallback;
invoke:
    Callback_InvokeActor(actor, *callback);
    return 0;
success:
    return 1;
}

static inline u32 Vorn_ActorFlags(struct SceneActorRegistryResetView *actor, u32 maskInput)
{
    u32 mask = maskInput;
    return actor->flags2CC & mask;
}

void sub_080AF2BC(struct SceneActorRegistryResetView *actor)
{
    struct VornChaseGroup *group = (void *)&actor->group;

    if (Chase_TakeArrived(actor)) {
        /* This state consumes entry without an additional entry action. */
    }
    if ((u8)Callback_InvokeActor(actor, actor->update270))
        return;
    if (sub_0812F3CC(actor))
        return;
    if ((s32)actor->counter2AC > 0x3c) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->category);
        Chase_SetState(actor, 3, 1, 0);
        Chase_SetCtl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        if (Chase_MotionFlags(actor, 0x80)) {
            struct SceneActorReactionCommand *command = &group->command;
            void *payload = group->control;
            u32 kind = 12;
            command->duration = 30;
            command->payload = payload;
            command->first = 0;
            command->second = 0;
            command->kind = kind;
            VornRoute_Arrive(actor);
        } else if (Vorn_ActorFlags(actor, 0x10)) {
            struct SceneActorReactionCommand *command = &group->command;
            void *payload = actor->entryTarget228;
            u32 kind = 7;
            command->duration = 30;
            command->payload = payload;
            command->first = 0;
            command->second = 0;
            command->kind = kind;
            Chase_SnapToRoute(group->destination, &group->route);
            if (!Vorn_TryDestination(actor, group, 0x200)) {
                Chase_SetCtl(actor, SceneActorControl_OnIdle, 0);
                Chase_SetState(actor, 3, 0, 0);
            } else {
                group->destination->pad = 1;
            }
        } else {
            struct SceneActorReactionCommand *command = &group->command;
            void *payload = actor->entryTarget228;
            u32 kind = 2;
            command->duration = 30;
            command->payload = payload;
            command->first = 0;
            command->second = 0;
            command->kind = kind;
            actor->field2C2 = 64;
        }
    } else {
        actor->counter2AC++;
    }
}

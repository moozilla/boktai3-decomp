// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "scene_actor_reaction.h"
#include "scene_actor_terrain.h"
#include "player.h"
// confidence=low: Golem behavior table dispatches charge pursuit using stored heading, speed and stamina.
u8 Golem_InvokeEnabledBehavior(struct SceneActorRegistryResetView *actor);
void SceneActor_AccelerateForTerrain(struct SceneActorRegistryResetView *);
u8 Actor_StepTowardTargetAxis(struct SceneActorRegistryResetView *, void *, u32, u32, s32, u32);
s32 Math_Atan2(s32, s32);
s32 SceneActorTerrain_CompareNeighborHeight(s32, s32, s32);
void Skeleton_StepPosition(struct ContactPosition *, s32);
s32 sub_080C47DC(void *);
void sub_0807E334(struct SceneActorRegistryResetView *);
void SceneActorReaction_SlideBack(void);
void Golem_UpdateChargeStop(void);
void Golem_UpdateChargeRecovery(void);

#define U16(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define BODY      Golem_ActorOf(body)
struct GolemBody {
    u8 unknown0[0x59];
    u8 direction;
    u8 unknown5A[0x5D0 - 0x5A];
    u8 *route5D0;
    u8 unknown5D4[0x625 - 0x5D4];
    u8 flag625;
    u8 unknown626[2];
    u32 flags628;
    u8 unknown62C[0x680 - 0x62C];
    s16 stamina680, charge682;
    u8 unknown684[2];
    u16 counter686;
    u16 charge688;
    u8 unknown68A[4];
    u8 direction68E, unknown68F, direction690, direction691;
    u8 unknown692[2];
    struct ContactPosition home694, target69C;
};

static inline struct SceneActorRegistryResetView *Golem_ActorOf(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor;
}
static inline s16 Golem_StaminaAt(s16 *stamina)
{
    return *stamina;
}
static inline u8 Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}
static inline u8 TakeFlag2B1(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2B1) {
        actor->field2B1 = 0;
        return 1;
    }
    return 0;
}
static inline u32 CellIndex(struct ContactPosition *p)
{
    s32 x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline u32 CellHeight(struct ContactPosition *position, u32 cell)
{
    u32 shape, height;
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = gTerrainMap;
        u32 offset = cell * 4 + 12;
        data = map->cells + offset;
    }
    shape = *data >> 4;
    height = (*data & 15) << 8;
    if (shape == 1)
        goto slopeZ;
    if (shape == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= *((u8 *)position + 4);
    goto done;
slopeX:
    height -= *(u8 *)position;
done:
    return height;
}
static inline s32 SlotIndex(u8 *partner)
{
    if (partner[8] <= 3)
        return partner[8];
    return -1;
}
static inline u32 IsDazzled(struct Player *player)
{
    u32 mask = 0x20000;
    return player->statusFlags & mask;
}
static inline s32 Wrap(s32 d)
{
    if (d > 128)
        d -= 256;
    else if (d < -128)
        d += 256;
    return d;
}
static inline s32 AngularDistance(s32 first, s32 second)
{
    s32 gap = Wrap(first - second);
    if (gap < 0)
        gap = -gap;
    return gap;
}
static inline s32 PositionDirection(struct ContactPosition *position)
{
    return Math_Atan2(position->x, position->z);
}

struct GolemRouteLink {
    u8 unknown0[8];
    s16 *point;
};
#define PTR(a, o) (*(void **)((u8 *)(a) + (o)))

extern u8 *gUnknown_02000580[];
struct GolemReactionTarget {
    u8 unknown0[8];
    u8 playerIndex;
    u8 unknown9[3];
    struct ContactPosition position;
};

struct GolemReactionPlayerCell {
    u16 unknown0[3];
    u16 index;
};
struct GolemReactionPlayer {
    u8 unknown0[0x20];
    u32 flags;
    struct GolemReactionTarget target;
    u8 unknown38[8];
    struct GolemReactionPlayerCell *cell;
};

struct GolemReactionBody {
    u8 unknown0[0x624];
    u8 responseCount;
    u8 unknown625[3];
    u32 flags628;
    u8 unknown62C[0x54];
    s16 routeDelay;
    u8 unknown682[0x2A];
    u16 shakeStrength, shakeTimer;
};

struct GolemReactionRoutePoint {
    s16 x, z;
};
struct GolemReactionRouteLink {
    u8 unknown0[8];
    struct GolemReactionRoutePoint *point;
    u8 unknownC[8];
};
struct GolemReactionSavedControl {
    void *control;
    u8 state, phase, behavior, kind;
};
struct GolemReactionTurnState {
    u8 direction, savedDirection;
    s8 turnsRemaining;
    u8 unknown3;
};
struct GolemReactionGroup {
    u8 unknown0[0x40];
    s16 flags;
    u16 field42, timer44, unknown46;
    void *homeControl;
    struct SceneActorRegistryControl control;
    u8 unknown68[0xC];
    struct GolemReactionRouteLink homeRoute;
    u8 unknown88[4];
    struct GolemReactionSavedControl saved;
    u8 unknown94[0x162];
    u8 hitReactionLatch;
    u8 unknown1F7[5];
    void *route;
    struct ContactPosition *destination;
    struct GolemReactionTurnState turn;
    void *contactControl;
    u8 unknown20C[0x10];
    void *turnControl, *routePhaseCallback, *fallback;
};

struct GolemReactionTracking {
    struct GolemReactionTarget *target;
    struct ContactPosition destination;
    u8 unknownC, heading, unknownE, flags;
};

struct GolemReactionActor {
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
    struct GolemReactionTracking tracking;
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
    struct GolemReactionBody *body;
    struct GolemReactionGroup group;
};

static inline struct GolemReactionGroup *GolemReaction_GroupOf(void *object)
{
    struct GolemReactionActor *actor = object;
    struct GolemReactionGroup *group = &actor->group;
    return group;
}

static inline void GolemReaction_SetActorFlags(void *object, u32 flags)
{
    struct GolemReactionActor *actor = object;
    actor->actorFlags |= flags;
}
static inline u8 GolemReaction_Test(u32 value, u32 mask)
{
    if (value & mask)
        return 1;
    return 0;
}

static inline u8 GolemReaction_TestField(u16 *field, u32 mask)
{
    if (*field & mask)
        return 1;
    return 0;
}

static inline u16 GolemReaction_ReadMotionFlags(void *object)
{
    struct GolemReactionActor *actor = object;
    return actor->motionFlags;
}
static inline u16 GolemReaction_MotionFlags(void *object, u32 mask)
{
    struct GolemReactionActor *actor = object;
    u16 value = GolemReaction_ReadMotionFlags(actor);
    return value & mask;
}

static inline u32 GolemReaction_Bits32(u32 *field, u32 mask)
{
    return *field & mask;
}

static inline void GolemReaction_InstallControl(void *object, void *callback, u32 kind)
{
    struct GolemReactionActor *actor = object;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->control = callback;
}

static inline void GolemReaction_ResetMotionControl(void *object)
{
    struct GolemReactionActor *actor = object;
    actor->field2C8 = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}

static inline void GolemReaction_SetControl(void *object, void *callback, u32 kind)
{
    struct GolemReactionActor *actor = object;
    GolemReaction_InstallControl(actor, callback, kind);
    GolemReaction_ResetMotionControl(actor);
}

static inline void GolemReaction_SelectBehavior(void *object, u32 behavior)
{
    struct GolemReactionActor *actor = object;
    actor->behavior2AA = behavior;
}
static inline void GolemReaction_SelectPhase(void *object, u32 phase)
{
    struct GolemReactionActor *actor = object;
    actor->phase2A9 = phase;
}
static inline void GolemReaction_SelectState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct GolemReactionActor *actor = object;
    actor->state2A8 = state;
    GolemReaction_SelectPhase(actor, phase);
    GolemReaction_SelectBehavior(actor, behavior);
}

static inline void GolemReaction_SetEntryCounter(void *object, u32 value)
{
    struct GolemReactionActor *actor = object;
    actor->counter2AC = value;
}
static inline void GolemReaction_SetEntryLatch(void *object, u8 value)
{
    struct GolemReactionActor *actor = object;
    actor->field2B1 = value;
}
static inline void GolemReaction_ResetStateEntry(void *object)
{
    struct GolemReactionActor *actor = object;
    GolemReaction_SetEntryCounter(actor, 0);
    GolemReaction_SetEntryLatch(actor, 1);
}

static inline void GolemReaction_SetState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct GolemReactionActor *actor = object;
    GolemReaction_SelectState(actor, state, phase, behavior);
    GolemReaction_ResetStateEntry(actor);
}

static inline void GolemReaction_SetPhase(void *object, u32 phase, u32 behavior)
{
    struct GolemReactionActor *actor = object;
    GolemReaction_SelectState(actor, 0, phase, behavior);
    GolemReaction_SetEntryCounter(actor, 0);
    actor->field2B1 = 1;
}

static inline void GolemReaction_SetBehavior(void *object, u32 behavior)
{
    struct GolemReactionActor *actor = object;
    GolemReaction_SetPhase(actor, 0, behavior);
}

static inline struct EngineMap *GolemReaction_CurrentMap(void)
{
    return gTerrainMap;
}
struct GolemReactionTerrainCell {
    u8 attributes;
    u8 tile;
    u16 flags;
};
struct GolemReactionTerrainGrid {
    u32 field0;
    s16 width, height;
    s16 originX, originZ;
    struct GolemReactionTerrainCell cells[1];
};
struct GolemReactionTerrainOverride {
    u16 flags;
    u16 index;
    struct GolemReactionTerrainCell properties;
};
static inline struct GolemReactionTerrainCell *GolemReaction_MapCell(struct EngineMap *map,
                                                                     s32 cell)
{
    return &((struct GolemReactionTerrainGrid *)map->cells)->cells[cell];
}
static inline struct GolemReactionTerrainCell *GolemReaction_CellProperties(s32 cell)
{
    struct GolemReactionTerrainOverride *override =
        (void *)TerrainModifiers_FindCellOverride(cell, 1);
    if (override)
        return &override->properties;
    return GolemReaction_MapCell(GolemReaction_CurrentMap(), cell);
}
static inline u8 GolemReaction_CoordinateFraction(s16 coordinate)
{
    return coordinate;
}
static inline u32 GolemReaction_MapRowStart(const struct EngineMap *map, s32 row)
{
    return map->rows[row];
}
static inline s32 GolemReaction_CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return GolemReaction_MapRowStart(GolemReaction_CurrentMap(), z) + x;
}

static inline s32 GolemReaction_CellAt(struct ContactPosition *position)
{
    return GolemReaction_CellIndex(position->x >> 8, position->z >> 8);
}

static inline u32 GolemReaction_HeightAt(s32 cell, struct ContactPosition *position)
{
    struct GolemReactionTerrainCell *data = GolemReaction_CellProperties(cell);
    u32 kind, height;
    kind = data->attributes >> 4;
    height = (data->attributes & 15) << 8;
    switch (kind) {
        case 1:
            height -= GolemReaction_CoordinateFraction(position->z);
            break;
        case 2:
            height -= GolemReaction_CoordinateFraction(position->x);
            break;
    }
    return height;
}

static inline u32 GolemReaction_Height(struct ContactPosition *position)
{
    return GolemReaction_HeightAt(GolemReaction_CellAt(position), position);
}

static inline void GolemReaction_SnapToRoute(struct ContactPosition *position,
                                             struct GolemReactionRouteLink *route)
{
    position->x = route->point->x;
    position->z = route->point->z;
    position->y = GolemReaction_Height(position);
}

static inline void GolemReaction_ClearBits(u16 *field, u32 bits)
{
    *field &= ~bits;
}

static inline u16 *GolemReaction_MotionFlagsOf(struct GolemReactionActor *actor)
{
    return &actor->motionFlags;
}

static inline struct ContactPosition *GolemReaction_MotionOf(struct GolemReactionActor *actor)
{
    return &actor->motion;
}

static inline u8 GolemReaction_TryRoute(struct GolemReactionActor *actor, void *route,
                                        struct ContactPosition *position,
                                        struct ContactPosition *target)
{
    s32 result;
    if (!Nav_IsPositionInMesh(route, position, target)) {
        GolemReaction_ClearBits(GolemReaction_MotionFlagsOf(actor), 0x200);
        return 0;
    } else {
        result = Terrain_ApplyBlocked(route, position, target);
        if (result) {
            if (result != 2)
                Memory_Clear(GolemReaction_MotionOf(actor), 8);
            return 1;
        } else {
            GolemReaction_ClearBits(GolemReaction_MotionFlagsOf(actor), 0x200);
            return 0;
        }
    }
}
static inline void *GolemReaction_CurrentControl(void *object)
{
    struct GolemReactionActor *actor = object;
    return actor->control;
}

static inline u8 GolemReaction_ControlKind(struct GolemReactionActor *actor)
{
    return actor->field2B5;
}

static inline u8 GolemReaction_CurrentState(struct GolemReactionActor *actor)
{
    return actor->state2A8;
}

static inline u8 GolemReaction_CurrentPhase(struct GolemReactionActor *actor)
{
    return actor->phase2A9;
}

static inline u8 GolemReaction_CurrentBehavior(struct GolemReactionActor *actor)
{
    return actor->behavior2AA;
}

static inline void GolemReaction_SaveControl(void *p, void *object)
{
    struct GolemReactionActor *actor = object;
    struct GolemReactionSavedControl *packet = p;
    packet->control = GolemReaction_CurrentControl(actor);
    packet->kind = GolemReaction_ControlKind(actor);
    packet->state = GolemReaction_CurrentState(actor);
    packet->phase = GolemReaction_CurrentPhase(actor);
    packet->behavior = GolemReaction_CurrentBehavior(actor);
}

struct GolemRandomTableView {
    const u16 *samples;
};
#define GolemReaction_NextSample(table_, seed_, wrap_, bits_)                                      \
    ({                                                                                             \
        const struct GolemRandomTableView *table_view_ = (table_);                                 \
        const u16 *samples_ = table_view_->samples;                                                \
        u32 *cursor_ = (seed_);                                                                    \
        u32 wrap_mask_ = (wrap_);                                                                  \
        u32 result_mask_ = (bits_);                                                                \
        u16 index_ = (*cursor_ + 1) & wrap_mask_;                                                  \
        u16 sample_;                                                                               \
        *cursor_ = index_;                                                                         \
        sample_ = samples_[index_];                                                                \
        sample_ &= result_mask_;                                                                   \
        sample_;                                                                                   \
    })
static inline u8 GolemReaction_RandomDirectionExcept(u8 current, const u16 *randomSamples)
{
    s32 tries;
    struct GolemRandomTableView table = {randomSamples};
    for (tries = 0; tries < 4; tries++) {
        u8 direction = GolemReaction_NextSample(&table, &gRandomIndex, 1023, 3) << 6;
        if (direction != current)
            return direction;
    }
    return current;
}

static inline void GolemReaction_BeginTurn(void *obj, u8 saved, const u16 *randomSamples)
{
    struct GolemReactionActor *actor = obj;
    struct GolemReactionGroup *group = GolemReaction_GroupOf(obj);
    if (!GolemReaction_MotionFlags(actor, 0x400) &&
        !GolemReaction_TestField((u16 *)&group->flags, 4)) {
        group->turn.direction =
            GolemReaction_RandomDirectionExcept(actor->direction, randomSamples);
        GolemReaction_SaveControl(&group->saved, actor);
        group->turn.savedDirection = saved;
        GolemReaction_SetControl(actor, group->turnControl, 0x1B);
        GolemReaction_SetState(actor, 3, 1, 0);
        group->turn.turnsRemaining = 6;
    }
}

static inline s16 GolemReaction_MapWidth(struct EngineMap *map)
{
    return ((struct GolemReactionTerrainGrid *)map->cells)->width;
}
static inline s16 GolemReaction_TerrainLevelHeight(u32 level)
{
    return level << 8;
}
#define GolemReaction_CellCenterCoordinate(coordinate_)                                            \
    ({                                                                                             \
        s32 grid_coordinate_ = (coordinate_);                                                      \
        (s16)(((u32)grid_coordinate_ << 8) + 0x80);                                                \
    })

static inline void GolemReaction_CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, GolemReaction_MapWidth(GolemReaction_CurrentMap()));
    s32 z = Div(cell, GolemReaction_MapWidth(GolemReaction_CurrentMap()));
    position->x = GolemReaction_CellCenterCoordinate(x);
    {
        u32 attributes = GolemReaction_CellProperties(cell)->attributes;
        u32 height = 15;
        height &= attributes;
        position->y = GolemReaction_TerrainLevelHeight(height);
    }
    position->z = GolemReaction_CellCenterCoordinate(z);
}

static inline s32 GolemReaction_PlayerSlot(struct GolemReactionTarget *target)
{
    if (target->playerIndex <= 3)
        return target->playerIndex;
    return -1;
}
/* A successful cell-center reroute returns one. Other paths leave the
 * caller to try the separate partner-position route. */
static inline u8 GolemReaction_Arrive(void *obj)
{
    struct ContactPosition target;
    struct GolemReactionActor *actor = obj;
    struct GolemReactionGroup *group = GolemReaction_GroupOf(obj);
    struct GolemReactionTracking *tracking = &actor->tracking;
    s32 cell;
    s32 player;
    const u16 *randomSamples = gRandomTable;
    void **callback;
    GolemReaction_SnapToRoute(group->destination, &group->homeRoute);
    if (GolemReaction_Test(gEngineFlags, 0x4800)) {
        struct GolemReactionTarget *t = tracking->target;
        if (!t)
            goto invalid_target;
        player = GolemReaction_PlayerSlot(t);
        if (player < 0)
            goto invalid_target;
        cell = ((struct GolemReactionPlayer *)gUnknown_02000580[player])->cell->index;
    } else {
        struct GolemReactionTarget *t;
        asm("" : : "l"(tracking) : "r0", "r1", "r2");
        t = tracking->target;
        cell = GolemReaction_CellIndex(t->position.x >> 8, t->position.z >> 8);
        player = 0;
    }
    if (cell != actor->terrainCell &&
        !GolemReaction_Bits32(&((struct GolemReactionPlayer *)gUnknown_02000580[player])->flags,
                              0x20000))
        goto reroute;
    if (GolemReaction_MotionFlags(actor, 0x400))
        return 0;
    {
        u32 bits = 4;
        group->flags &= ~bits;
    }
    if (GolemReaction_MotionFlags(actor, 0x80)) {
        GolemReaction_SetControl(actor, group->homeControl, 0x1A);
        GolemReaction_SetBehavior(actor, 12);
    } else {
        GolemReaction_SetControl(actor, actor->idleControl, 1);
        GolemReaction_SetBehavior(actor, 5);
        GolemReaction_SnapToRoute(group->destination, &group->homeRoute);
        (group->destination)->y =
            GolemReaction_HeightAt(GolemReaction_CellAt(group->destination), group->destination);
        (group->destination)->pad = 0;
    }
    {
        u8 saved = actor->direction;
        GolemReaction_BeginTurn(obj, saved, randomSamples);
    }
    sub_0807E334(obj);
    actor->reactionTimer = 0x20;
    return 0;
reroute: {
    GolemReaction_CellCenter(cell, &target);
    if (GolemReaction_TryRoute(obj, group->route, &actor->position, &target))
        goto success;
}
invalid_target:
    callback = &group->fallback;
    Callback_InvokeActor(actor, *callback);
    return 0;
success:
    return 1;
}

static inline void SetControl(struct SceneActorRegistryResetView *actor, u32 kind, void *control)
{
    GolemReaction_SetControl(actor, control, kind);
}
static inline void SetState(struct SceneActorRegistryResetView *actor, u8 state, u8 phase,
                            u8 behavior)

{
    actor->state2A8 = state;
    actor->phase2A9 = phase;
    actor->behavior2AA = behavior;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}
/* Give up the charge: drain the stamina and switch to the recover control. */
static inline void Golem_Recover(struct GolemBody *body)
{
    body->stamina680 -= 30;
    body->direction691 = body->direction690;
    GolemReaction_SetPhase(BODY, 2, 7);

    {
        void *target = SceneActorReaction_SlideBack;
        SetControl(BODY, 0x2B, target);
    }
}
static inline void SetStateReset(struct SceneActorRegistryResetView *actor, u8 state, u8 phase,
                                 u8 behavior, u32 reset)
{
    actor->state2A8 = state;
    actor->phase2A9 = phase;
    actor->behavior2AA = behavior;
    actor->counter2AC = reset;
    actor->field2B1 = 1;
}
static inline void SetControlReset(struct SceneActorRegistryResetView *actor, u32 kind,
                                   void *control, u8 state, u32 reset)
{
    actor->field2B2 = 1;
    actor->field2B0 = state;
    actor->field2B5 = kind;
    actor->target = control;
    actor->field2C8 = reset;
    {
        u32 *flags = &actor->flags114;
        s32 mask = ~1;
        *flags &= mask;
    }
    actor->word104 = reset;
}
static inline void Golem_CompleteRecovery(struct GolemBody *body, s16 *stamina)
{
    u16 remaining = (u16)*stamina - 30;
    u8 state = 0;
    u32 reset = 0;
    asm("" : "+r"(state), "+r"(reset));
    *stamina = remaining;
    body->direction691 = body->direction690;
    SetStateReset(BODY, state, 2, 7, reset);
    {
        void *target = SceneActorReaction_SlideBack;
        SetControlReset(BODY, 0x2B, target, state, reset);
    }
}
static inline s32 Golem_TurnGap(struct GolemBody *body)
{
    return AngularDistance(body->direction690, body->direction68E);
}
static inline void SetBehavior(void *object, u32 behavior)
{
    struct SceneActorRegistryResetView *actor = object;
    GolemReaction_SelectBehavior(actor, behavior);
    GolemReaction_ResetStateEntry(actor);
}
static inline void Golem_Turn(void *object)
{
    struct GolemBody *body = object;
    body->direction691 = body->direction690;
    body->direction = body->direction690;
    body->stamina680 -= 10;
    if (Golem_StaminaAt(&body->stamina680) <= 0) {
        void *target = Golem_UpdateChargeStop;
        SetControl(BODY, 0x27, target);
        SetBehavior(BODY, 3);
    } else {
        body->target69C = *(struct ContactPosition *)(body->route5D0 + 0x1C);
        {
            void *target = Golem_UpdateChargeRecovery;
            SetControl(BODY, 0x26, target);
        }
        SetBehavior(BODY, 2);
    }
}
static inline void Golem_Retarget(struct SceneActorRegistryResetView *actor, struct GolemBody *body)
{
    s32 d = AngularDistance(actor->fieldE9, body->direction68E);
    if (d <= 15 && actor->terrainCell != U16(actor, 0x2F6)) {
        body->target69C = body->home694;
        sub_080C47DC(body);
    }
}

static inline struct GolemBody *Golem_BodyOf(void *object)
{
    struct GolemReactionActor *actor = object;
    struct GolemBody *body = (void *)actor->body;
    return body;
}
static inline void SetCommand(struct SceneActorReactionCommand *command, void *payload, u32 kind,
                              u32 duration)
{
    command->duration = duration;
    command->payload = payload;
    command->first = 0;
    command->second = 0;
    command->kind = kind;
}
void Golem_UpdateChargePursuit(struct GolemReactionActor *actor)
{
    u8 *group = (void *)GolemReaction_GroupOf(actor);
    struct GolemBody *body = Golem_BodyOf(actor);
    struct ContactPosition diff;
    void *route;
    s16 *stamina;
    if (TakeFlag2B1(actor))
        body->flag625 = 1;
    if (Golem_InvokeEnabledBehavior(actor))
        return;
    if (body->flag625 == 1 && body->charge682 == 0) {
        SceneActorPlacement_PlayVariantEventSound((void *)actor, 4);
        body->flag625 = 0;
    }
    SceneActor_AccelerateForTerrain(actor);
    if (Test(gEngineFlags, 0x4800)) {
        u8 *partner = (u8 *)actor->tracking.target;
        s32 index;
        if (!partner)
            goto route;
        index = SlotIndex(partner);
        if (index < 0)
            goto route;
        if (IsDazzled(gPlayers[index])) {
            u32 mask = 0x80000;
            u8 held = Test(body->flags628, mask);
            if (!held) {
                Golem_Recover(body);
                return;
            }
        }
    } else if (IsDazzled(gPlayers[0])) {
        u32 mask = 0x80000;
        u8 held = Test(body->flags628, mask);
        if (!held) {
            Golem_Recover(body);
            return;
        }
    }
route:
    route = *(void **)(group + 0x1FC);
    {
        u16 flag = *(u16 *)route & 4;
        if (flag) {
            if (Actor_StepTowardTargetAxis(actor, route, 24, 24, body->charge682, 0)) {
                s32 distance;
                s32 d;
                body->target69C = body->home694;
                SceneActorTerrain_Subtract(&diff, &body->target69C, &actor->position);
                distance = diff.x * diff.x + diff.z * diff.z;
                {
                    u8 *facing = &body->direction68E;
                    body->flag625 = 1;
                    d = Wrap(actor->tracking.heading - *facing);
                }
                if (d < 0)
                    d = -d;
                if (d <= 15 && distance <= 0xFFFE && body->charge682 > 199) {
                    stamina = &body->stamina680;
                    goto drain;
                }
                {
                    u32 facing = body->direction68E;
                    s32 a = AngularDistance(PositionDirection(&diff), facing);
                    if (a <= 15) {
                        u32 cell = CellIndex(&body->target69C);
                        u32 height = *SceneActorTerrain_GetCell(cell) & 15;
                        u32 direction = ((body->direction68E + 0x20) & 0xFF) >> 6;
                        if (!SceneActorTerrain_CompareNeighborHeight(cell, height, direction))
                            Skeleton_StepPosition(&body->target69C, direction);
                        sub_080C47DC(body);
                    } else if ((u32)(a - 0x34) <= 0x18)
                        sub_080C47DC(body);
                }
                if (Golem_TurnGap(body) > 31) {
                    asm("" : "+r"(body));
                    Golem_Turn(body);
                    return;
                }
                SceneActorTerrain_Subtract(
                    &diff, (struct ContactPosition *)((u8 *)actor->tracking.target + 0xC),
                    &actor->position);
                distance = diff.x * diff.x + diff.z * diff.z;
                if (distance <= 0xFFFE && body->charge682 > 199) {
                    if (Test(gEngineFlags, 0x4800)) {
                        u8 *partner = (u8 *)actor->tracking.target;
                        s32 index;
                        if (!partner)
                            goto recover;
                        index = SlotIndex(partner);
                        if (index < 0)
                            goto recover;
                        if (IsDazzled(gPlayers[index]))
                            goto recover;
                        body->charge688 = 400;
                    } else {
                        if (IsDazzled(gPlayers[0]))
                            goto recover;
                        body->charge688 = 400;
                    }
                }
            recover:
                asm("" : "+r"(body));
                stamina = &body->stamina680;
            drain:
                Golem_CompleteRecovery(body, stamina);
                return;
            }
            Golem_Retarget(actor, body);
            asm("" : "+r"(body));
            if (Golem_TurnGap(body) > 31) {
                Golem_Turn(body);
                return;
            }
        } else {
            if (Actor_StepTowardTargetAxis(actor, route, 24, 24, body->charge682, 0)) {
                body->target69C = body->home694;
                sub_080C47DC(body);
            } else
                Golem_Retarget(actor, body);
            asm("" : "+r"(body));
            if (Golem_TurnGap(body) > 31) {
                Golem_Turn(body);
                return;
            }
        }
    }
    if (Golem_StaminaAt(&body->stamina680) > 0)
        goto advance;
    SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
    SetState(actor, 3, 1, 0);
    {
        void *target = SceneActorReaction_RestoreAfterDelay;
        SetControl(actor, 0xE, target);
    }
    GolemReaction_ClearBits(GolemReaction_MotionFlagsOf(actor), 0x100);
    if (GolemReaction_MotionFlags(actor, 0x80)) {
        SetCommand((void *)(group + 0x8C), *(void **)(group + 0x48), 12, 30);
        if (!GolemReaction_Arrive(actor))
            return;
        actor->reactionTimer = 0x20;
        goto advance;
    } else {
        GolemReaction_SetActorFlags(actor, 0x10);
        actor->reactionTimer = 0x40;
        SetCommand((void *)(group + 0x8C), actor->idleControl, 7, 60);
        {
            struct ContactPosition *dest = *(struct ContactPosition **)(group + 0x200);
            struct GolemRouteLink *link = (void *)(group + 0x74);
            dest->x = link->point[0];
            dest->z = link->point[1];
            dest->y = CellHeight(dest, CellIndex(dest));
        }
        (*(struct ContactPosition **)(group + 0x200))->pad = 1;
        if (!GolemReaction_TryRoute(actor, PTR(group, 0x1FC), &actor->position,
                                    *(struct ContactPosition **)(group + 0x200))) {
            Callback_InvokeActor(actor, *(void **)(group + 0x224));
            return;
        }
    }
advance:
    body->counter686++;
    actor->counter2AC++;
}

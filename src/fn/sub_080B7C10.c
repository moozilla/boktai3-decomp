#include "global.h"
// MATCHING_CONCESSION: register-pinning
#include "scene_actor_reaction.h"
#include "scene_actor_terrain.h"
// confidence=low: neighboring Skeleton controls establish provisional role
void sub_0807E334(void *);

struct ApproachRoutePoint {
    s16 x, z;
};
struct ApproachRouteLink {
    u8 unknown0[8];
    struct ApproachRoutePoint *point;
};
struct ApproachTarget {
    u8 unknown0[8];
    u8 playerIndex;
    u8 unknown9[3];
    struct ContactPosition position;
};
struct ApproachPlayerCell {
    u8 unknown0[6];
    u16 cell;
};
struct ApproachPlayer {
    u8 unknown0[0x20];
    u32 flags;
    u8 unknown24[0x1C];
    struct ApproachPlayerCell *cell;
};
extern struct ApproachPlayer *gPlayers[4];

struct ApproachSaved {
    void *target;
    u8 state, phase, behavior, kind;
};
struct ApproachGroup {
    u8 unknown0[0x40];
    u16 flags414, field416, field418;
    u8 unknown46[2];
    void *entryControl41C;
    u8 unknown4C[0x28];
    struct ApproachRouteLink link;
    u8 unknown80[0xC];
    struct ApproachSaved saved;
    u8 unknown94[0x168];
    void *routeObject;
    struct ContactPosition *destination;
    u8 direction, savedDirection, timer, unknown207;
    u8 unknown208[0x14];
    void *control;
    u8 unknown220[4];
    void *failure;
};

static inline void InstallControl(void *object, void *control, u32 kind)
{
    struct SceneActorRegistryResetView *actor = object;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->target = control;
}
static inline void ClearWordFlags(u32 *flags, u32 bits)
{
    s32 mask = ~bits;
    *flags &= mask;
}
static inline void SetMotionCallback(void *object, void *control)
{
    struct SceneActorRegistryResetView *actor = object;
    actor->word104 = (u32)control;
}
static inline void ResetMotionControl(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    actor->field2C8 = 0;
    ClearWordFlags(&actor->flags114, 1);
    SetMotionCallback(actor, 0);
}
static inline void SetControl(void *object, void *control, u32 kind)
{
    struct SceneActorRegistryResetView *actor = object;
    InstallControl(actor, control, kind);
    ResetMotionControl(actor);
}
static inline void SelectState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct SceneActorRegistryResetView *actor = object;
    actor->state2A8 = state;
    actor->phase2A9 = phase;
    actor->behavior2AA = behavior;
}
static inline void ResetStateEntry(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}
static inline void SetState(void *object, u32 state, u32 phase, u32 behavior)
{
    struct SceneActorRegistryResetView *actor = object;
    SelectState(actor, state, phase, behavior);
    ResetStateEntry(actor);
}
static inline void SetPhase(void *object, u32 phase, u32 behavior)
{
    struct SceneActorRegistryResetView *actor = object;
    SetState(actor, 0, phase, behavior);
}
static inline void SetBehavior(void *object, u32 behavior)
{
    struct SceneActorRegistryResetView *actor = object;
    SetPhase(actor, 0, behavior);
}
static inline u32 CellIndex(struct ContactPosition *p)
{
    s32 x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
struct SkeletonTerrainCell {
    u8 attributes;
    u8 unknown1[3];
};
static inline struct SkeletonTerrainCell *CellInMap(struct EngineMap *map, u32 cell)
{
    u32 offset = cell * sizeof(struct SkeletonTerrainCell) + 12;
    return (void *)(map->cells + offset);
}
static inline struct SkeletonTerrainCell *CellProperties(u32 cell)
{
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        return (void *)(data + 4);
    else {
        return CellInMap(gTerrainMap, cell);
    }
}
static inline u32 TerrainShape(struct SkeletonTerrainCell *cell)
{
    return cell->attributes >> 4;
}
static inline u32 TerrainLevel(struct SkeletonTerrainCell *cell)
{
    return cell->attributes & 15;
}
static inline u8 CoordinateFraction(s16 coordinate)
{
    return coordinate;
}
static inline u32 HeightFromLevel(u32 level)
{
    return level << 8;
}
static inline u32 CellHeight(struct ContactPosition *position, u32 cell)
{
    struct SkeletonTerrainCell *data = CellProperties(cell);
    u32 shape = TerrainShape(data);
    u32 height = HeightFromLevel(TerrainLevel(data));
    switch (shape) {
        case 1:
            height -= CoordinateFraction(position->z);
            break;
        case 2:
            height -= CoordinateFraction(position->x);
            break;
    }
    return height;
}
struct SkeletonTerrainDimensions {
    u8 unknown0[4];
    s16 width;
};
static inline struct EngineMap *CurrentMap(void)
{
    return gTerrainMap;
}
static inline s16 MapWidth(struct EngineMap *map)
{
    return ((struct SkeletonTerrainDimensions *)map->cells)->width;
}
#define CellCenterCoordinate(coordinate_)                                                          \
    ({                                                                                             \
        s32 grid_coordinate_ = (coordinate_);                                                      \
        (s16)(((u32)grid_coordinate_ << 8) + 0x80);                                                \
    })
static inline void CellCenter(s32 cell, struct ContactPosition *position)
{
    s32 x = Mod(cell, MapWidth(CurrentMap()));
    s32 z = Div(cell, MapWidth(CurrentMap()));
    position->x = CellCenterCoordinate(x);
    position->y = HeightFromLevel(TerrainLevel(CellProperties(cell)));
    position->z = CellCenterCoordinate(z);
}
static inline u8 IsScenePaused(void)
{
    if (gEngineFlags & 0x4800)
        return 1;
    return 0;
}
static inline u8 TestFlag16(u16 *p, u32 mask)
{
    if (*p & mask)
        return 1;
    return 0;
}
static inline u8 MoveTo2(struct SceneActorRegistryResetView *actor, void *route,
                         struct ContactPosition *position, struct ContactPosition *destination)
{
    s32 result;
    if (!Nav_IsPositionInMesh(route, position, destination)) {
        {
            u16 *flags = &actor->flags2D4;
            u32 mask = ~0x200;
            u32 value = *flags;
            mask &= value;
            *flags = mask;
        }
        return 0;
    } else {
        result = Terrain_ApplyBlocked(route, position, destination);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->motion, 8);
            return 1;
        } else {
            {
                u16 *flags = &actor->flags2D4;
                u32 mask = ~0x200;
                u32 value = *flags;
                mask &= value;
                *flags = mask;
            }
            return 0;
        }
    }
}
struct SkeletonRandomTable {
    const u16 *samples;
};
#define Skeleton_NextRandom(table_, seed_, wrap_, bits_)                                           \
    ({                                                                                             \
        const struct SkeletonRandomTable *random_table_ = (table_);                                \
        const u16 *samples_ = random_table_->samples;                                              \
        u32 *cursor_ = (seed_);                                                                    \
        u32 wrap_mask_ = (wrap_);                                                                  \
        u32 result_mask_ = (bits_);                                                                \
        u32 index_ = (*cursor_ + 1) & wrap_mask_;                                                  \
        u16 sample_;                                                                               \
        *cursor_ = index_;                                                                         \
        sample_ = samples_[index_];                                                                \
        sample_ &= result_mask_;                                                                   \
        sample_;                                                                                   \
    })
static inline u8 PickDirection(struct SceneActorRegistryResetView *actor, const u16 *samples)
{
    register u32 current asm("r5") = actor->direction;
    s32 i;
    u32 direction;
    struct SkeletonRandomTable table = {samples};
    i = 0;
    do {
        direction = Skeleton_NextRandom(&table, &gRandomIndex, 0x3FF, 3) << 6;
        if (direction != current)
            goto chosen;
    } while (++i <= 3);
    direction = current;
chosen:
    return direction;
}
static inline u8 CurrentControlKind(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->field2B5;
}
static inline u8 CurrentState(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->state2A8;
}
static inline u8 CurrentPhase(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->phase2A9;
}
static inline u8 CurrentBehavior(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->behavior2AA;
}
static inline void *CurrentControl(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->target;
}
static inline void SaveControl(struct ApproachSaved *saved, void *object)
{
    saved->target = CurrentControl(object);
    saved->kind = CurrentControlKind(object);
    saved->state = CurrentState(object);
    saved->phase = CurrentPhase(object);
    saved->behavior = CurrentBehavior(object);
}
static inline u16 ReadMotionFlags(void *object)
{
    struct SceneActorRegistryResetView *actor = object;
    return actor->flags2D4;
}
static inline void Resume(struct SceneActorRegistryResetView *raw, u8 direction, const u16 *samples)
{
    struct SceneActorRegistryResetView *actor = raw;
    struct ApproachGroup *group = (void *)&raw->group;
    u32 mask = 0x400;
    if (!(ReadMotionFlags(raw) & mask) && !TestFlag16(&group->flags414, 4)) {
        group->direction = PickDirection(actor, samples);
        SaveControl(&group->saved, actor);
        group->savedDirection = direction;
        SetControl(actor, group->control, 0x1B);
        SetState(actor, 3, 1, 0);
        group->timer = 6;
    }
    sub_0807E334(raw);
}
static inline u16 MotionFlags(void *object, u32 mask)
{
    struct SceneActorRegistryResetView *actor = object;
    u16 value = ReadMotionFlags(actor);
    value &= mask;
    return value;
}
static inline void ClearGroupFlags(u16 *flags, u32 bits)
{
    struct GroupBits {
        s16 bits : 16;
    };
    s32 mask = ~bits;
    ((struct GroupBits *)flags)->bits &= mask;
}
static inline u8 ReturnHome(void *p)
{
    struct SceneActorRegistryResetView *actor = p;
    struct ApproachGroup *group = (void *)&actor->group;
    struct ContactPosition *destination;
    struct ApproachTarget **target = (void *)&actor->fieldDC;
    u32 cell;
    s32 slot;
    u32 mask;
    u16 test;
    const u16 *samples = gRandomTable;
    destination = actor->state5D4;
    destination->x = ((struct ApproachRouteLink *)&actor->route)->point->x;
    destination->z = ((struct ApproachRouteLink *)&actor->route)->point->z;
    destination->y = CellHeight(destination, CellIndex(destination));
    if (IsScenePaused()) {
        register struct ApproachTarget *volatile selected asm("r1") = *target;
        if (!selected)
            goto fail;
        {
            u32 index = selected->playerIndex;
            slot = -1;
            if (index <= 3)
                slot = index;
        }
        if (slot < 0)
            goto fail;
        cell = gPlayers[slot]->cell->cell;
    } else {
        cell = CellIndex(&(*target)->position);
        slot = 0;
    }
    if (cell == actor->terrainCell || (gPlayers[slot]->flags & (mask = 0x20000))) {
        mask = 0x400;
        test = MotionFlags(actor, mask);
        if (test)
            return 0;
        ClearGroupFlags(&group->flags414, 4);
        mask = 0x80;
        test = MotionFlags(actor, mask);
        if (test) {
            {
                void *control = group->entryControl41C;
                SetControl(actor, control, 0x1A);
            }
            SetBehavior(actor, 12);
        } else {
            {
                void *control = actor->entryTarget228;
                SetControl(actor, control, 1);
            }
            SetBehavior(actor, 5);
            destination = group->destination;
            {
                struct ApproachRouteLink *link = &group->link;
                destination->x = link->point->x;
                destination->z = link->point->z;
            }

            destination->y = CellHeight(destination, CellIndex(destination));
            group->destination->y = CellHeight(group->destination, CellIndex(group->destination));
            group->destination->pad = 0;
        }
        Resume(p, actor->direction, samples);
        actor->field2C2 = 0x20;
        return 0;
    } else {
        struct ContactPosition center;
        CellCenter(cell, &center);
        if (!MoveTo2(p, group->routeObject, &actor->position, &center)) {
        fail:
            Callback_InvokeActor(actor, group->failure);
            return 0;
        }
        return 1;
    }
}

struct SkeletonSelectionContext {
    u8 unknown0[0x703];
    u8 attempts;
    u8 unknown704[4];
    u32 nearDistance, farDistance;
};
extern const u8 gUnk_0824E250[];
void SceneActorReaction_ResetResponseState(void *, const void *, u32);
u32 Skeleton_TrySelectRetreatCell(struct SceneActorRegistryResetView *, u32);
// confidence=low: selects retreat or route recovery by context distance thresholds
void Skeleton_SelectDistanceReaction(struct SceneActorRegistryResetView *actor)
{
    struct SkeletonSelectionContext *context = actor->context;
    struct ApproachGroup *group = (void *)&actor->group;
    SceneActorReaction_ResetResponseState((u8 *)actor + 0x460, gUnk_0824E250, 0x4F5);
    context->attempts++;
    if (actor->distanceF0 < context->nearDistance) {
        {
            u8 *direction = &actor->direction;
            s32 prior = *direction;
            *direction = actor->fieldE9 + 0x80;
            if (!(u8)Skeleton_TrySelectRetreatCell(actor, prior))
                return;
        }
        {
            SetControl(actor, SceneActorControl_OnIdle, 0x10);
            SetBehavior(actor, 15);
        }
    } else if (actor->distanceF0 > context->farDistance) {
        if (!actor->fieldDC)
            actor->fieldDC = (u32)((u8 *)gPlayers[0] + 0x24);
        if (ReturnHome(actor)) {
            SetControl(actor, group->entryControl41C, 0x1A);
            SetBehavior(actor, 12);
        }
    } else {
        if (!actor->fieldDC)
            actor->fieldDC = (u32)((u8 *)gPlayers[0] + 0x24);
        if (ReturnHome(actor)) {
            SetControl(actor, group->entryControl41C, 0x1A);
            SetBehavior(actor, 12);
        }
    }
}

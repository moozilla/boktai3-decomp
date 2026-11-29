#ifndef GUARD_SCENE_ACTOR_REACTION_H
#define GUARD_SCENE_ACTOR_REACTION_H
#include "scene/actor/scene_actor_reset.h"
#include "scene/collision/scene_actor_restoration.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_placement.h"
/* Tentative reaction callbacks. This overlays only fields directly used by the
 * 080800A4 cohort; the shared reset-phase view owns the common prefix. */
struct SceneActorReactionGroup {
    u8 unknown0[0x24];
    void *collider;
    u8 unknown28[0x18];
    u16 flags414, field416, timer418;
    u8 unknown46[6];
    struct SceneActorRegistryControl control;
};
struct SceneActorReactionCommand {
    u8 unknown0[8];
    u8 first, second, kind, unknownB;
    u32 duration;
    void *payload;
};
struct SceneActorReactionTail {
    u8 unknown0[0x5D4];
    struct ContactPosition *destination;
};
void SceneActorControl_OnIdle(u8 *);
s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);
s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);
struct SceneActorReactionMotionFlags {
    s16 bits : 16;
};
static inline void SceneActorReaction_EnableMotionFlags(u32 mask, u16 *field)
{
    struct SceneActorReactionMotionFlags *flags = (void *)field;
    flags->bits |= mask;
}

static inline u8 SceneActorReaction_TakePrepared(struct ChaseActor *actor)
{
    if (actor->base.field2B2) {
        actor->base.field2B2 = 0;
        return 1;
    }
    return 0;
}
static inline void SceneActorReaction_BeginRevival(struct RoomActor *actor, s16 health)
{
    actor->health = health;
    actor->colliderA.responseValue = 60;
}

/* Reset the pursuit flags and the control counters when a reaction takes over. */
static inline void SceneActorReaction_ResetRouteControl(struct ChaseActor *actor,
                                                        struct SceneActorRegistryControl *control)
{
    u32 *flags = &actor->base.behaviorFlags;
    u32 mask = ~0x141C0;
    *flags &= mask;
    control->targetId = 0;
    control->field14 = 0;
    control->timer = 0;
}

static inline void SceneActorReaction_Show(struct ChaseActor *actor)
{
    if (actor->base.drawableKind == 0)
        ((struct SceneActorRegistrySequenceDrawable *)actor->base.drawable)->flags &= ~1;
    else
        ((struct SceneActorRegistryTileDrawable *)actor->base.drawable)->flags &= ~1;
}
static inline void SceneActorReaction_ResetAnimation(struct ChaseActor *actor, u32 phase)
{
    actor->base.state2A8 = 3;
    actor->base.phase2A9 = phase;
    actor->base.behavior2AA = 0;
    actor->base.counter2AC = 0;
    actor->base.field2B1 = 1;
}
static inline void SceneActorReaction_SetControl(struct ChaseActor *actor, u32 kind, void *control)
{
    actor->base.field2B2 = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = control;
    actor->base.field2C8 = 0;
    actor->base.pendingControlFlags &= ~1;
    actor->base.pendingControl = 0;
}
static inline u32 SceneActorReaction_TerrainHeight(struct ContactPosition *position)
{
    s32 x = position->x >> 8, z = position->z >> 8;
    u32 cell, flags, shape, height;
    u8 *data;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        cell = 0;
    else
        cell = gTerrainMap->rows[z] + x;
    data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else
        data = gTerrainMap->cells + cell * 4 + 12;
    flags = *data;
    shape = flags >> 4;
    height = (flags & 15) << 8;
    if (shape == 1)
        height -= *(u8 *)&position->z;
    else if (shape == 2)
        height -= *(u8 *)&position->x;
    return height;
}
#endif

#ifndef GUARD_NAMED_OBJECT_H
#define GUARD_NAMED_OBJECT_H
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/collision/contact_swarm.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/terrain/terrain_collision.h"

/* Tentative: a scripted scene object (kinds 0-3) from the 12-slot pool owned by
 * gNamedActorManager. Slots are 0x19C bytes. */
struct NamedObjectArgs {
    u16 count, pad;
    u32 *values;
};
struct NamedObject;
typedef void (*NamedObjectHandler)(struct NamedObject *);
struct NamedObject {
    struct ContactSwarmSprite sprite;
    u8 anim[0x1C];
    struct DisplaySequenceState sequence;
    struct ContactPosition motion; /* this frame's movement, carried to attached actors */
    u8 unknown60[0x54];
    s16 index;
    s16 state;
    s16 flags;
    u8 stage, unknownBB;
    s16 timer;
    u16 speed, limit;
    s16 verticalImpulse;
    u32 enterScript, script, exitScript;
    u16 row;
    u16 trailPhase;
    s32 lowerHeight, upperHeight;
    u32 name, field_E0;
    NamedObjectHandler handlers[3];
    u8 routeId, routeParameter, routePoint, kind;
    struct SceneActorRouteCursor route;
    struct SceneActorBody body;
    struct TerrainCellOverride registration;
    struct TerrainCellOverride cellRegistrations[4];
    u8 cellRegistered[4];
};
typedef char NamedObjectSizeCheck[(sizeof(struct NamedObject) == 0x19C) ? 1 : -1];
struct NamedObjectManager {
    struct Task task;
    void *sequences;
    struct NamedObject slots[12];
    u32 used, followName, tetherName;
    u8 movementSoundActive;
};
typedef char NamedObjectManagerSizeCheck[(sizeof(struct NamedObjectManager) == 0x137C) ? 1 : -1];
static inline void MovingPlatform_EnableFlags(u16 mask, struct NamedObject *object)
{
    object->flags = mask | object->flags;
}
static inline void MovingPlatform_DisableFlags(u16 mask, struct NamedObject *object)
{
    object->flags &= ~mask;
}
struct NamedObject *MovingPlatform_AllocateSlot(struct NamedObjectManager *);
struct NamedObject *MovingPlatform_FindByName(u32);
struct NamedObject *MovingPlatform_GetFollowTarget(void);
void MovingPlatformActor_PlayMovementSound(struct NamedObject *);
void MovingPlatform_TryCapturePlayer(struct NamedObject *);
void MovingPlatform_ClampTetherAtBarrier(struct NamedObject *);
void MovingPlatform_UpdateTerrainRegistration(struct NamedObject *);
void MovingPlatform_UpdateEntryTrigger(struct NamedObject *);
void MovingPlatform_ClampTetherToPlatform(struct NamedObject *);
void MovingPlatform_ConstrainPlayer(struct NamedObject *);
void MovingPlatform_ConstrainTether(struct NamedObject *);
u8 MovingPlatform_IsMovementBlockedByTether(struct NamedObject *);
s32 Route_GetCurrentPointNodeId(void *);
u32 MovingPlatform_IsWithinRoutePointBounds(struct SceneActorRouteCursor *,
                                         const struct ContactPosition *, u32, u32);
u8 MovingPlatform_IsPlayerWithinContactBounds(struct NamedObject *);
struct NamedObject *MovingPlatform_FindNearPosition(const struct ContactPosition *);
void Sound_PlaySong(u32);
#endif

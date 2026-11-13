#ifndef GUARD_OCTOPUS_H
#define GUARD_OCTOPUS_H
#include "scene_actor_chase_reaction.h"
#include "scene_actor_control_phase.h"
#include "scene_actor_terrain.h"
#include "scene_actor_attachment.h"
#include "scene_actor_control_motion.h"
#include "scene_actor_restoration.h"
#include "scene_actor_placement.h"
#include "scene_actor_availability.h"
#include "scene_event_dispatch.h"
#include "actor_animation_controller.h"
#include "scene_actor_init_group.h"
#include "scene_actor_init_dispatch.h"
#include "scene_actor_init_graphics.h"
#include "scene_actor_init_body.h"
#include "scene_body_api.h"
#include "display_sequence_inline.h"
#include "script_utility.h"
#include "player.h"
#include "gba/macro.h"
#include "gba/syscall.h"
#include "debug.h"

/* Capture and defeat reuse the eight-byte motion record at 0x624. */
union OctopusMotionState {
    struct ContactPosition vector;
    struct { u32 unknown; u32 flags; } hold;
    struct { u32 unknown; u16 reserved; s16 speed; } spin;
};
struct Octopus {
    void *object;
    void *drawable;
    u8 drawableKind;
    u8 unknown9[3];
    struct SceneEventReceiver receiver;
    u8 unknown34[0xC];
    u8 movementProbe[0x10];
    struct SceneActorBody body;
    u8 category;
    u8 unknown99;
    u16 field9A;
    s16 health;
    u8 field9E, field9F, fieldA0, fieldA1;
    u16 fieldA2, fieldA4;
    s16 attachmentLimit; /* +0xA6: signed attachment restart threshold. */
    s16 fieldA8;
    u16 fieldAA;
    u32 fieldAC;
    s16 defaultHealth;
    u16 fieldB2;
    struct SceneActorAttackParameters attacks;
    struct SceneActorChaseTracking tracking;
    u8 unknown100[4];
    u32 word104;
    u32 word108, word10C, word110;
    u32 flags114;
    struct SceneActorDefaultControl saved;
    struct ContactCollider colliderA;
    struct ContactCollider colliderB;
    u16 alternatePalette; /* +0x1DC: selected by status bit 0x4000. */
    u16 paletteBank;
    u16 basePaletteBank;
    u16 paletteAlternateBank;
    u16 alternateOffset; /* +0x1E4: alternate palette offset. */
    u16 paletteOffset;
    u16 field1E8;
    u16 field1EA;
    u32 field1EC, field1F0;
    u32 field1F4, defeatScript;
    u32 scriptParameters[5];
    u8 unknown210[0xC];
    void *target;
    void *field220;
    void *entryTarget224;
    void *entryTarget228;
    void *savedTarget;
    void *reactionTarget230;
    void *deathControl; /* +0x234: controller installed by defeat dispatch. */
    void *field238, *field23C;
    void *field240;
    u8 unknown244[4];
    void *callback248;
    void *messageCallback;
    union SceneActorCommandTable commandTable;
    u8 unknown254[4];
    void *updateCallback, *destroyCallback;
    union SceneActorAnimationQuerySlot animationQuery;
    void *damageCallback, *contactCallback;
    void *update26C;
    union SceneActorContactQuerySlot contactQuery;
    void *contextCallback, *defaultReaction;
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
    u8 enabled, field2B5, field2B6, animationIndex;
    u16 field2B8;
    u8 unknown2BA[2];
    u16 defeatTimer;
    u16 groundHeight2BE;
    u16 flags2C0, field2C2;
    u32 profileMode;
    u16 field2C8;
    u16 field2CA;
    u32 flags2CC;
    u32 flags2D0;
    u16 flags2D4;
    u16 flags2D6;
    u32 field2D8, field2DC, field2E0;
    u16 reactionSoundVariant;
    u16 field2E6;
    u16 field2E8;
    u16 field2EA;
    struct ContactPosition secondaryMotion;
    u16 terrainCell;
    u16 previousTerrainCell;
    u16 savedTargetCell;
    u16 regionId;
    struct ContactPosition previousPosition;
    u32 field304;
    u32 profileId;
    u32 field30C;
    struct ContactPosition reactionStart,
        reactionEnd; /* +0x310/+0x318: reaction position snapshots. */
    u8 shadow[0xAC]; /* +0x320: first byte gates the shadow enable/disable API. */
    u8 field3CC, unknown3CD[3];
    void *context;
    struct SceneActorChaseGroup group;
    union OctopusMotionState motion;
    u32 captureFlags;
    u32 notificationActorId;
    s16 missedTargets, targetWaitLimit;
    u8 startTick, holdTicks, interval, unknown63B;
};
struct OctopusOffset { u16 x, y, z, pad; };
struct OctopusDeferredResponse {
    struct SceneActorChaseSavedControl snapshot;
    u8 state, phase, behavior, unknownB;
    u32 delay;
    void *control;
};
struct OctopusSpriteDrawable {
    struct ActorSprite sprite;
    u8 unknown24[8];
    u8 animation[0x1C];
    struct DisplaySequenceState sequence;
    void *resource;
};
struct OctopusPlacement { u32 xy, z; };
s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);
s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);
static inline u8 SceneActorReaction_TakePrepared(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2B2) {
        actor->field2B2 = 0;
        return 1;
    }
    return 0;
}
static inline void Octopus_ResetPhase(struct SceneActorRegistryResetView *actor)
{
    u8 *state = &actor->state2A8;
    u32 zero = 0;
    *state = zero;
    actor->phase2A9 = zero;
    actor->behavior2AA = zero;
    actor->counter2AC = zero;
    actor->field2B1 = 1;
}
#endif

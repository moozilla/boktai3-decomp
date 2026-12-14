#ifndef GUARD_PAIRED_SCENE_ACTOR_H
#define GUARD_PAIRED_SCENE_ACTOR_H

#include "scene/collision/contact_collider.h"
#include "player/target_registry/target_registry.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "engine/video/display_sequence.h"
#include "scene/actor/motion_track.h"
#include "engine/video/anim_sprite.h"
#include "engine/task.h"

struct PairedHalfGraphics {
    u8 unknown0[6];
    u16 paletteIndex;
    u8 unknown8[4];
    u16 *palette;
    u8 unknown10[0xC];
    struct DisplaySequenceState sequence;
};
struct PairedSceneHalf {
    struct ContactSwarmSprite sprite;
    struct PairedHalfGraphics graphics;
    struct MotionTrack motion;
    struct ContactPosition *origin;
    u8 unknown94[8];
    struct ContactPosition offset;
    struct ContactPosition targetPosition;
    u16 heading, scale;
    u16 burstKind; /* second argument of ImpactBurst_EmitBurst when the half hits the ground */
    s16 trailEnabled; /* Vanargand_EmitPartTrail leaves afterimages while set (Vanargand_SetPartTrail) */
    struct ContactCollider bodyCollider, damageCollider;
    s32 mode;
    u32 actionFlags, actionCounters[2];
    u8 state, requestedState, entered, actionEntered, finished, unknown171;
    u16 active;
    s16 health, maxHealth;
    u32 stateTimer, hitFlags;
    u16 damage, specialDamage, flashTimer;
    u8 hiddenTimer;
    u8 hitBearing;       /* direction the last hit came from (VanargandCombat_InitializeContact) */
    u16 damageShift;     /* hits are divided by 1 << damageShift (VanargandCombat_InitializeContact) */
    u16 specialDefense;  /* subtracted from a special hit (VanargandCombat_BeginTimedState); script 'W' */
    u8 unknown18C[4];
    u16 *palettes[3];
    u32 shake;
    u8 shadow[0x6C];
    struct MotionTarget target;
};
struct VanargandAttackPair {
    struct Task task;
    struct AnimSprite animSprite;
    struct AnimSpriteResource resource;
    struct PairedSceneHalf halves[2];
    const void *effectResource;
    u16 palettes[7][16];
    u32 selectedMask;
};
static inline void PairedSceneHalf_BeginActionPhase(struct PairedSceneHalf *half, u32 phase)
{
    half->actionCounters[0] = phase;
    half->actionCounters[1] = 0;
    half->actionEntered = 1;
}
static inline u8 PairedSceneHalf_IsAlive(const struct PairedSceneHalf *half)
{
    u8 alive = 0;
    if (half->health > 0)
        alive = 1;
    return alive;
}
s32 PairedSceneActor_ApplyToActiveHalf(struct VanargandAttackPair *, u32 value);
s32 PairedSceneActor_ApplyToSelectedHalves(struct VanargandAttackPair *, u32 mask, u32 value);
u32 PairedSceneActor_AreSelectedHalvesFinished(struct VanargandAttackPair *);
s32 ScenePair_CountPositiveCounters(struct VanargandAttackPair *);
void PairedSceneActor_UpdateHalfPresentation(struct VanargandAttackPair *, struct PairedSceneHalf *);
void Vanargand_ResetState(struct PairedSceneHalf *, s32);
void PairedSceneActor_InitializeHalf(struct PairedSceneHalf *, void *, s32);
s32 Vanargand_InitializePartController(struct VanargandAttackPair *, void *origin, u16 (*palettes)[16], s32 mode);

typedef char PairedSceneHalfSizeCheck[sizeof(struct PairedSceneHalf) == 0x21c ? 1 : -1];
typedef char VanargandAttackPairSizeCheck[sizeof(struct VanargandAttackPair) == 0x5b8 ? 1 : -1];

#endif

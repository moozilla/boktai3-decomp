#ifndef GUARD_SCENE_COMBAT_ACTOR_H
#define GUARD_SCENE_COMBAT_ACTOR_H
#include "scene/collision/contact_collider.h"
#include "monsters/armor/armor_palette_controller.h"
#include "monsters/armor/armor_part_queue.h"

struct ParticleVector {
    s32 x : 16, y : 16, z : 16;
    u32 : 16;
};
union ParticleVectorStorage {
    struct ParticleVector packed;
    u16 components[4];
    s16 signedComponents[4];
};
union SceneCombatPosition {
    struct { u16 x, floor, z, padding; } values;
    u16 components[4];
};
struct BouncingParticleSprite {
    u32 flags;
    u8 unknown4[2], phase, unknown7[9];
    u16 frame;
    u8 unknown12[0xA];
    union ParticleVectorStorage position;
    u8 unknown24[8];
};
struct BouncingSceneParticle {
    void (*update)(struct BouncingSceneParticle *), (*destroy)(struct BouncingSceneParticle *);
    struct BouncingParticleSprite sprite;
    union ParticleVectorStorage velocity;
    s16 floor;
    u8 bounced;
};
struct ParticleAnimation {
    u8 unknown0[6];
    u16 paletteId;
    u8 unknown8[4];
    void *palette;
    u8 unknown10[0xC];
};
struct SceneCombatSnapshot {
    u8 phase, mode;
    u16 counter, timer, value6, value8, valueA, savedAttack, savedDefense;
};
struct SceneCombatState {
    struct SceneCombatSnapshot common;
    u16 value10, value12;
};
struct ActorControllerNavigation {
    u16 probe[6];
    struct ContactPosition position;
    u8 unknown14[0x1C];
    struct ContactPosition referencePosition;
};
struct ActorControllerMotion {
    u32 unknown0, flags;
};
struct ActorControllerColliderGroup {
    struct ActorControllerMotion motion;
    u8 unknown8[8];
    struct ContactCollider colliders[4];
};
struct ActorControllerVelocity {
    s16 x, y, z;
};

/* The first members of struct AnimSprite, as the combat actor embeds it at 0xB4. */
struct SceneCombatAnimHead {
    u16 glyphKind, stamp;
    u8 active, unknown5;
    u16 value6;
    u32 flags; /* bit 0 hides the sprite */
};

/* One actor owns two loose particles, a facing marker, and nine fragments. */
/* SceneCombatActor.flags bit set while the actor guards (tentative). */
#define SCENE_COMBAT_ACTOR_GUARDING 2

struct SceneCombatActor {
    u8 unknown0[0x18];
    struct ActorControllerNavigation navigation;
    struct ActorControllerVelocity velocity;
    u8 unknown58[0x5C];
    /* 0xB4: an embedded AnimSprite (engine/video/anim_sprite.h); the members from
     * animationFrame through palette are its elapsed, durationScale, frameIndex, status,
     * position, paletteBank and palette. */
    struct SceneCombatAnimHead anim;
    u16 animationFrame;
    u8 unknownC2[2];
    u16 animationDuration;
    u8 unknownC6[2];
    u16 animationEvent;
    u8 unknownCA[7];
    u8 animationStatus;
    u8 unknownD2[2];
    union SceneCombatPosition position;
    u8 unknownDC[0x12];
    u16 paletteId;
    u8 unknownF0[0xC];
    void *palette;
    u8 unknown100[0x80];
    struct ActorControllerColliderGroup colliderGroup;
    struct ParticleAnimation fragmentAnimations[2];
    struct ParticleAnimation particleAnimation, markerAnimation;
    struct BouncingSceneParticle looseParticles[2];
    struct BouncingSceneParticle facingMarker;
    struct BouncingSceneParticle fragments[9];
    struct ArmorPaletteController paletteController;
    u8 unknownADC[0x4A];
    u16 attack, defense;
    u8 unknownB2A[8];
    u16 flags;
    u8 unknownB34[4];
    u8 kind, heading;
    u8 targetHeading, motionHeading;
    u8 behavior, behaviorPhase, behaviorCounter;
    u8 action, actionPhase, actionReady, actionCounter, animationComplete;
    u8 shakeStrength;
    u8 unknownB45[0x13];
    struct ArmorLaunchGroup parts;
    struct SceneCombatState state;
};
typedef char SceneCombatActorSize[(sizeof(struct SceneCombatActor) == 0x1134) ? 1 : -1];

s32 Callback_InvokeActor(void *, void *);
void Sprite_UnlinkFromList(void *, u32);
void Sprite_Init(void *, void *, s32);
void SceneParticle_UpdateBounce(struct BouncingSceneParticle *);
void BouncingEffect_RemoveSprite(struct BouncingSceneParticle *);
void ActorOverlay_InitSprite(struct SceneCombatActor *);
void SceneCombatActor_InitBouncingParticle(struct SceneCombatActor *);
extern const u8 gSceneCombatActorBouncingParticleFrames[], gActorMarkerFacingSpriteFrames[], gActorOverlaySpriteFrames[];
extern const u8 gActorMarkerFragmentFrames[], gActorMarkerFragmentAnimations[][9];
/* Animation request: keyframe index into gArmorActorKeyframes, a flag and a mode byte. Directional
 * tables hold four, one per facing quadrant ((heading + 0x60) >> 6 & 3). */
struct ArmorAnimationRequest {
    u16 index;
    u8 flag;
    u8 mode;
};
extern const struct ArmorAnimationRequest gActorControllerResetMotionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerAttackAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerMovingAttackAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerFadeTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerFadeTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerSoundedTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerSoundedTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerPaletteTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gDirectionalActorSequenceAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredMidAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredEndAnimations[4];
extern const struct ArmorAnimationRequest gArmorActorFixedSpeedMotionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredMidNoSoundAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredMidRestoreAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerBounceAnimations[4];
extern const struct ArmorAnimationRequest gArmorDefeatAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerBreakApartAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerBreakApartFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerChargeAttackAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerChargeAttackFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerChargeAttackEndAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerDelayedTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerRetreatAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerTimedMotionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerStopAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerArmorTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerHeavyAttackAnimation;
extern const struct ArmorAnimationRequest gActorControllerHeavyAttackFollowAnimation;
extern const struct ArmorAnimationRequest gActorControllerFixedTransitionAnimation;
#endif

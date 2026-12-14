#ifndef GUARD_SCENE_COMBAT_ACTOR_H
#define GUARD_SCENE_COMBAT_ACTOR_H
#include "engine/engine.h"
#include "engine/video/anim_sprite.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/scene_event_types.h"
#include "scene/collision/contact_collider.h"
#include "scene/terrain/nav_mesh.h"
#include "player/target_registry/target_registry.h"
#include "monsters/armor/armor_palette_controller.h"
#include "monsters/armor/armor_part_queue.h"
#include "monsters/armor/armor_ai.h"

struct ParticleVector {
    s32 x : 16, y : 16, z : 16;
    u32 : 16;
};
union ParticleVectorStorage {
    struct ParticleVector packed;
    u16 components[4];
    s16 signedComponents[4];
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
/* 0x1120: scratch of the kind's decision routine (sArmorTypeUpdateCallbacks). The kinds give
 * the halfwords their own meanings; the names are the reading most kinds share (cooldowns that
 * count down, timers that count up). Armor_InitFromScript clears the block per kind. */
struct SceneCombatSnapshot {
    u8 step;               /* the decision routine's step (a switch in every routine) */
    u8 mode;               /* a second selector some kinds keep (Cloud, Frost: boost on) */
    s16 attackCooldown;    /* counts down; the next attack waits for 0 */
    s16 secondaryCooldown; /* counts down */
    /* Earth+: counts up to its part attack (300 frames); Cloud and Black Knight: the
     * sidestep cooldown (Armor_TrySidestepOnContact, 300 frames) */
    s16 sequenceTimer;
    s16 modeTimer;
    s16 stepTimer;
    s16 savedAttack, savedDefense; /* attack and defense at creation (Flame, Frost, Dual) */
};
/* The Bronze and Iron Armors (kinds 0 and 1) keep a saved position where the others keep
 * secondaryCooldown, sequenceTimer and modeTimer (-0x8000 for "none" at creation):
 * Armor_SaveCurrentPosition, Armor_IsNearSavedPosition. */
struct ArmorAnchorSnapshot {
    u8 step, mode;
    s16 attackCooldown;
    struct ContactPosition savedPosition;
    s16 savedAttack, savedDefense;
};
struct ArmorDecisionTail {
    struct SceneCombatSnapshot snapshot;
    s16 cycleTimer; /* Flame: past 300 frames the Armor drops its parts (Armor_DecideFlame) */
    u16 unused;
};
/* Three readings of the same 0x14 bytes. */
union SceneCombatState {
    struct SceneCombatSnapshot common;
    struct ArmorAnchorSnapshot anchor;
    struct ArmorDecisionTail full;
};
struct ActorControllerColliderGroup {
    struct MotionTarget motionTarget; /* actor +0x180 */
    struct ContactCollider colliders[4];
};
/* Armor_Create allocates 0x1134 bytes. Navigation reads the body position.
 * The animation has a separate position for display and shadow updates. */
struct SceneCombatActor {
    struct Task task;
    struct NavMeshRoute navigation;
    struct SceneActorBody body; /* 0x3C */
    u8 probeFlags;              /* movement probe starts at 0x84 */
    u8 unknown85[0xF];
    struct AnimSpriteResource animationData; /* 0x94 */
    struct AnimSprite anim;                  /* 0xB4 */
    struct ScaledShadow shadow;              /* 0x114 */
    struct ActorControllerColliderGroup colliderGroup;
    struct ParticleAnimation fragmentAnimations[2];
    struct ParticleAnimation particleAnimation, markerAnimation;
    struct BouncingSceneParticle looseParticles[2];
    struct BouncingSceneParticle facingMarker;
    struct BouncingSceneParticle fragments[9];
    struct ArmorPaletteController paletteController; /* 0x650 */
    struct SceneMessageReceiver messages;            /* 0xADC */
    struct ContactPosition recoil;                   /* 0xB10, x and z decay toward zero */
    u32 actorId;                                     /* 0xB18 */
    s16 health, maxHealth;
    s16 guardHealth, maxGuardHealth, guardThreshold;
    s16 attack, defense;
    s16 rewardId;
    s16 contactCooldown;
    s16 lastContactFlags;
    s16 contactHundredths;
    u16 flags;    /* enum ArmorFlag */
    u32 fieldB34; /* only cleared (Armor_InitFromScript) */
    u8 kind;      /* enum ArmorKind */
    u8 heading;
    u8 targetHeading, motionHeading;
    u8 behavior;        /* enum ArmorBehavior */
    u8 behaviorPhase;   /* the behavior's step; ARMOR_PHASE_DONE when it has finished */
    u8 behaviorCounter; /* frames in the behavior */
    u8 action;          /* enum ArmorAction */
    u8 actionPhase;     /* ARMOR_PHASE_DONE when the action has finished */
    u8 actionReady;     /* the action can be interrupted by a new one */
    u8 actionCounter, animationComplete;
    u8 shakeStrength;
    /* Frames the circling behaviors approach directly instead (120 after the Armor runs into
     * a wall); Armor_DispatchBehaviorUpdate clears it in every other behavior. */
    u8 circleDelay;
    s16 attachmentTimer;
    struct ActorAttachmentSlotView *attachment;
    u32 defeatScript, contactScript, attackScript;
    struct ArmorLaunchGroup parts; /* 0xB58 */
    union SceneCombatState state;  /* 0x1120 */
};
typedef char SceneCombatActorSize[(sizeof(struct SceneCombatActor) == 0x1134) ? 1 : -1];

struct SceneCombatActor *Armor_Create(u16 actorId, u16 parameter);
s32 Armor_Update(struct SceneCombatActor *actor);
s32 Armor_Destroy(struct SceneCombatActor *actor);
s32 Armor_InitFromScript(struct SceneCombatActor *actor, u32 actorId, u32 unused);
s32 Armor_ReceiveTargetEvent(struct SceneActorBody *body, s32 event, s32 value);
void Armor_SetPlanarVelocity(struct SceneCombatActor *actor, s32 angle, s32 speed);

s32 Callback_InvokeActor(void *, void *);
void Sprite_UnlinkFromList(void *, u32);
void Sprite_Init(void *, void *, s32);
void SceneParticle_UpdateBounce(struct BouncingSceneParticle *);
void BouncingEffect_RemoveSprite(struct BouncingSceneParticle *);
void ActorOverlay_InitSprite(struct SceneCombatActor *);
void SceneCombatActor_InitBouncingParticle(struct SceneCombatActor *);
extern const u8 gSceneCombatActorBouncingParticleFrames[], gActorMarkerFacingSpriteFrames[],
    gActorOverlaySpriteFrames[];
extern const u8 gActorMarkerFragmentFrames[], gActorMarkerFragmentAnimations[][9];
/* Animation request: keyframe index into sArmorActorKeyframes, a flag and a mode byte. Directional
 * tables hold four, one per facing quadrant ((heading + 0x60) >> 6 & 3). */
struct ArmorAnimationRequest {
    u16 index;
    u8 flag;
    u8 mode;
};
extern const struct ArmorAnimationRequest gActorControllerFadeTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerSoundedTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerSoundedTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerPaletteTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredTransitionAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerLayeredTransitionFollowAnimations[4];
extern const struct ArmorAnimationRequest gDirectionalActorSequenceAnimations[4];
extern const struct ArmorAnimationRequest gArmorDefeatAnimations[4];
extern const struct ArmorAnimationRequest gActorControllerArmorTransitionAnimations[4];
#endif

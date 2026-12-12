#ifndef GUARD_SCENE_COMBAT_ACTOR_H
#define GUARD_SCENE_COMBAT_ACTOR_H
#include "engine/engine.h"
#include "engine/video/anim_sprite.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/actor/scene_event_types.h"
#include "scene/collision/contact_collider.h"
#include "player/target_registry/target_registry.h"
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
    s16 counter, timer, value6, value8, valueA;
    s16 savedAttack, savedDefense;
};
struct SceneCombatState {
    struct SceneCombatSnapshot common;
    s16 value10;
    u16 value12;
};
struct ActorControllerNavigation {
    u16 probe[6];
    struct ContactPosition position;
    u8 unknown14[0x10];
};
struct ActorControllerColliderGroup {
    struct MotionTarget motionTarget; /* actor +0x180 */
    struct ContactCollider colliders[4];
};
/* SceneCombatActor.flags bit set while the actor guards (tentative). */
#define SCENE_COMBAT_ACTOR_GUARDING 2

/* Armor_Create allocates 0x1134 bytes. Navigation reads the body position.
 * The animation has a separate position for display and shadow updates. */
struct SceneCombatActor {
    struct Task task;
    struct ActorControllerNavigation navigation;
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
    u16 lastContactId;
    s16 contactHundredths;
    u16 flags;
    u32 fieldB34;
    u8 kind, heading;
    u8 targetHeading, motionHeading;
    u8 behavior, behaviorPhase, behaviorCounter;
    u8 action, actionPhase, actionReady, actionCounter, animationComplete;
    u8 shakeStrength, fieldB45;
    s16 attachmentTimer;
    struct ActorAttachmentSlotView *attachment;
    u32 defeatScript, contactScript, attackScript;
    struct ArmorLaunchGroup parts; /* 0xB58 */
    struct SceneCombatState state; /* 0x1120 */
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
extern const u8 gSceneCombatActorBouncingParticleFrames[], gActorMarkerFacingSpriteFrames[], gActorOverlaySpriteFrames[];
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

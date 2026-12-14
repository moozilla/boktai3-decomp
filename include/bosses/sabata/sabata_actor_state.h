#ifndef GUARD_BOSSES_SABATA_SABATA_ACTOR_STATE_H
#define GUARD_BOSSES_SABATA_SABATA_ACTOR_STATE_H
#include "bosses/boss_actor.h"
#include "engine/video/anim_sprite.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/camera/camera_tracking.h"
#include "scene/collision/contact_collider.h"
#include "bosses/sabata/converging_particles.h"
/* Sabata: one task of 0xC68 bytes, boss slot 2. The first 0x174 bytes are the boss base
 * (include/bosses/boss_actor.h); the rest is Sabata's own. */
struct Sabata {
    struct BossActor base;
    u8 unknown174[4];
    struct ContactCollider attackCollider, bodyCollider, proximityCollider;
    u8 unknown274[0x288 - 0x274];
    u8 bounds[0x1C];
    struct ContactPosition destination;
    struct AnimSpriteResource animationResource;
    struct AnimSprite graphics;
    u8 effect[0xB0], shadow[0x40];
    void *frostEmitter;
    u8 unknown420[8];
    u8 proximityVolume[0x40];
    s16 height;
    u16 lastDamage;
    u32 hitAttributes;
    u8 slowDown, direction, hitParameter, impactCount;
    u8 recentHitCount, hitSequence, frontalImpact;
    u8 transitionBlocked;
    struct ContactPosition savedPosition;
    struct ContactPosition nearbyPosition;
    u8 unknown488[0x58];
    u8 movementMode; /* 0x4E0: 1 or 3 while moving to a path point (SabataAttackActor's name) */
    u8 unknown4E1;
    u8 targetReached; /* 0x4E2: set when the point is reached, taken by Sabata_TakeReachedTarget */
    u8 pathId, pointId, mode;
    u16 decisionTimeout;
    u8 request, requestedVariant, requestMode, requestPhase;
    s16 paletteRestoreTimer;
    u16 contactHoldoff;
    u16 hitstun;
    s16 floorHeight;
    s16 attackFlags;
    u8 unknown4F6[6];
    s16 hazardParameter;
    u8 unknown4FE[6];
    s8 paletteTimer;
    u8 unknown505, paletteMode, paletteShift;
    u8 unknown508[8];
    s8 randomOffset;
    u8 jitterTicks;
    u8 unknown512[0xC];
    u8 emitBursts, shakeTimer;
    struct ConvergingParticleGroup convergingParticles;
    struct ContactPosition offsetPoint;
    u16 effectPalettes[3][256];
    u16 paletteData[16];
    struct ContactPosition movementTarget;
    u8 unknownC28[8];
    struct CameraTracking camera;
    u32 summons[2];
};

typedef char SabataSizeCheck[sizeof(struct Sabata) == 0xC68 ? 1 : -1];

/* The owner retains this actor prefix at offset zero. */
struct SabataActorStateOwner {
    struct Sabata actor;
};

static inline void Sabata_SetState(struct Sabata *actor, u32 state)
{
    actor->base.actionAnimation = state;
}

/* Queue action VARIANT: its entry trigger is taken by SabataState_TakeEntryTrigger. */
static inline void Sabata_TriggerVariant(struct Sabata *actor, u32 active, u32 phase,
                                         u32 variant)
{
    actor->base.actionMode = active;
    actor->base.actionIndex = phase;
    actor->base.actionPhase = variant;
    actor->base.actionTimer = 0;
    actor->base.actionEnter = 1;
}

/* Hand the actor to CALLBACK at control phase PHASE, with fresh tick and sequence counters. */
static inline void Sabata_SetControl(struct Sabata *actor, void *callback, u8 phase)
{
    actor->base.actionState = phase;
    actor->base.actionCallback = callback;
    actor->base.callbackFrame = 0;
    actor->base.actionChanged = 1;
    actor->base.reactionPhase = 0;
    actor->base.reactionTimer = 0;
}
#endif

#ifndef GUARD_AXE_H
#define GUARD_AXE_H

#include "monsters/chase_actor.h"
#include "engine/math/scene_vec.h"
#include "engine/video/sprite.h"
#include "engine/video/display_sequence.h"
#include "scene/collision/contact_swarm.h"

/* One of the four afterimage sprites the axe leaves along its path (struct Axe + 0x708). */
struct AxeTrailSlot {
    struct DisplaySequenceSprite sprite;
    struct ContactSwarmGraphics graphics;
    struct DisplaySequenceState sequence;
    const void *resource;
    u16 lifetime, unknown5E;
};
typedef char AxeTrailSlotSize[(sizeof(struct AxeTrailSlot) == 0x60) ? 1 : -1];

#define AXE_BLACK_TRAIL_PALETTE 0x13C

#define AXE_NO_ROUTE_POINT 0xFF /* empty slot in Axe.recentRoutePoints */

/* Axe's class fields past the chase actor (Axe_Create allocates 0xF24 bytes; provisional). */
struct Axe {
    struct ChaseActor chase;
    u8 unknown624[0xE4];
    struct AxeTrailSlot trail[4];
    /* Effect palettes (Axe_InitEffectPalettes): all black, red (two halves: red, blue) and
     * white; the white one is followed by the original palette it fades back to. */
    u16 blackPalette[16];
    u16 redPalette[32];
    u16 whitePalette[32];
    struct ContactCollider auxiliaryAttack[3];
    struct ContactPosition trailPosition, trailVelocity;
    u8 trailAngle, trailHeading, trailSpinRate, unknownA37;
    struct DisplaySequenceSprite auxiliarySprite;
    struct SpriteRenderResource auxiliaryGraphics;
    struct DisplaySequenceState auxiliarySequence;
    struct ContactCollider attack[3];
    struct ContactCollider body[3];
    struct ContactPosition origin;
    u8 unknownC90[8];
    struct ContactPosition center;
    s16 radius;
    u8 unknownCA2[2];
    u8 speed;
    s8 direction;
    u8 heading;
    u8 shadowActive;
    u8 trailStartAngle;
    u8 angle;
    u8 unknownCAA;
    u8 flagsCAB;
    u8 auxiliaryShadow[0x40];
    struct ContactCollider extraAttack[2]; /* the axe actor's own pairs (Axe_InitColliders) */
    struct ContactCollider extraBody[2];
    u8 trailAngleDecay, returningTrailSpeed; /* keyword 'O' */
    u8 delay;
    u8 turnStep;
    u8 relocationDelay;
    u8 unknownE41[3];
    u16 nextTrail;   /* the trail slot the next afterimage uses */
    u16 trailSpacing; /* frames between afterimages */
    s32 healthThreshold;
    u32 flagsE4C;
    u8 unknownE50[6];
    u16 distance;
    u16 groundHeight;
    u8 unknownE5A[0x4E];
    u16 curveTime; /* 0..1024 along the movement curve, +128 per step */
    u8 hoverPhase; /* index into the sine table for the hover bob, +2 per frame */
    u8 hoverEnabled;
    s16 curve;
    u8 acceleration;
    u8 unknownEAF;
    u8 reactionCount; /* hits taken in a row; past 2 the axe answers (capped at 3) */
    u8 shakeFrames; /* frames of camera shake left (Axe_UpdateScreenShake) */
    u8 parameterEB2; /* the shake strength */
    u8 unknownEB3;
    u16 lowHealthThreshold; /* the second attack threshold, below healthThreshold */
    s16 routeId;
    u16 attackCooldowns[4]; /* counted down each frame (Axe_TickCooldowns) */
    u16 attackDelays[4];    /* what a cooldown restarts from */
    u8 recentRoutePoints[3];
    u8 recentRoutePointIndex;
    u8 unknownECC[4];
    u8 active;
    u8 lungeQueued;
    u8 sparkStep;
    u8 savedAngle;
    u16 reactionHoldTimer; /* while set, reactionFlags 0x20 is held (Axe_UpdateDamageSpin) */
    u8 damageSpinStarted;
    u8 variant;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    struct ContactPosition curveStart, curveEnd; /* the movement curve's endpoints */
    u32 clearF14[2];
    union {
        struct ContactPosition collision;
        struct SceneVec world;
    } target;
};
typedef char AxeSize[(sizeof(struct Axe) == 0xF24) ? 1 : -1];

static inline u16 *Axe_GetOriginalEffectPalette(struct Axe *axe)
{
    return &axe->whitePalette[16];
}


#endif // GUARD_AXE_H

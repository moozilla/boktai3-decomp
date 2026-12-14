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

/* Palette keys of the effect palettes below. */
#define AXE_BLACK_TRAIL_PALETTE 0x13C /* blackPalette: the afterimages' normal color */
#define AXE_RED_TRAIL_PALETTE   0x13D /* redPalette: afterimages of the lunge and the throw */
#define AXE_FLASH_PALETTE       0x13F /* flashPalette: its key */

#define AXE_NO_ROUTE_POINT 0xFF /* empty slot in Axe.recentRoutePoints */

/* A palette fading toward another bank over `remaining` frames (Axe_BeginPaletteTransition,
 * stepped by Axe_UpdatePaletteTransition); the channels are 8.8 fixed point. */
struct AxePaletteTransition {
    u16 colors[16];
    u16 remaining, destinationBank;
    s16 red[16], green[16], blue[16];
    s16 deltaRed[16], deltaGreen[16], deltaBlue[16];
};

/* Axe.flags. The four attack bits say which attack is under way; Axe_FireAttack picks the
 * colliders' attack entry from them. */
enum AxeFlag {
    AXE_FLAG_PALETTE_TRANSITION = 0x2, /* paletteTransition is running */
    AXE_FLAG_VANISHING = 0x4,          /* sinking away to relocate: no counterattack */
    AXE_FLAG_WANDERING = 0x10,         /* may wander between home-route points */
    AXE_FLAG_HIDDEN = 0x40,            /* vanished: its colliders are off */
    AXE_FLAG_FLASH_RISING = 0x80,      /* the attack flash brightens (else it fades) */
    AXE_FLAG_FLASH_ACTIVE = 0x100,     /* the attack flash palette is shown */
    AXE_FLAG_SLAM_ATTACK = 0x200,      /* attack entry 2 */
    AXE_FLAG_SPIN_ATTACK = 0x400,      /* attack entry 1 */
    AXE_FLAG_LUNGE_ATTACK = 0x800,     /* attack entry 2 at double power */
    AXE_FLAG_THROW_ATTACK = 0x1000,    /* attack entry 0 */
};

/* Axe.twinFlags: the second axe of the twin attack (Axe_RunTwinAttack). */
enum AxeTwinFlag {
    AXE_TWIN_HIT = 1,        /* the twin was struck (Axe_OnTwinBodyContact): it spins away */
    AXE_TWIN_ORBITING = 2,   /* the two axes circle a shared center */
    AXE_TWIN_ORBIT_WIDE = 4, /* the orbit has widened to its full radius */
};

/* The behavior table of state 0 phase 2 (sAxeBehaviorHandlers). An attack runs at an even
 * index; the odd index after it waits until the axe has vanished and reappeared. */
enum AxeBehavior {
    AXE_BEHAVIOR_SPIN = 0,
    AXE_BEHAVIOR_AFTER_SPIN = 1,
    AXE_BEHAVIOR_SLAM = 2,
    AXE_BEHAVIOR_AFTER_SLAM = 3,
    AXE_BEHAVIOR_LUNGE = 4,
    AXE_BEHAVIOR_AFTER_LUNGE = 5,
    AXE_BEHAVIOR_THROW = 6,
    AXE_BEHAVIOR_AFTER_THROW = 7,
    AXE_BEHAVIOR_TWIN = 8,
    AXE_BEHAVIOR_DECELERATING_ROUTE = 9,
    AXE_BEHAVIOR_ACCELERATING_ROUTE = 10,
};

/* The action table of state 0 phase 0 (sAxeActionHandlers). */
enum AxeAction {
    AXE_ACTION_HOVER = 0,
    AXE_ACTION_DRIFT = 1,
    AXE_ACTION_PURSUE = 2,
    AXE_ACTION_CIRCLE = 3,
    AXE_ACTION_RELOCATE = 4,
};

/* Axe's class fields past the chase actor (Axe_Create allocates 0xF24 bytes). The "trail" is the
 * four afterimages and the image of the thrown axe; the "twin" is the second axe of the twin
 * attack. */
struct Axe {
    struct ChaseActor chase;
    struct AxePaletteTransition paletteTransition;
    struct AxeTrailSlot trail[4];
    /* Effect palettes (Axe_InitEffectPalettes): all black, red (two halves: red, blue), white,
     * and a copy of the original palette whose color 1 the attack flash brightens. */
    u16 blackPalette[16];
    u16 redPalette[32];
    u16 whitePalette[16];
    u16 flashPalette[16];
    struct ContactCollider trailAttack[3]; /* along the thrown axe image (Axe_UpdateTrailColliders) */
    struct ContactPosition trailPosition, trailVelocity; /* the thrown axe image */
    u8 trailAngle, trailHeading, trailSpinRate, unknownA37;
    struct DisplaySequenceSprite twinSprite;
    struct SpriteRenderResource twinGraphics;
    struct DisplaySequenceState twinSequence;
    struct ContactCollider twinAttack[3];
    struct ContactCollider twinBody[3];
    struct ContactPosition twinOrigin; /* where the twin splits to: 256 west of the axe */
    u8 unknownC90[8];
    struct ContactPosition orbitCenter;
    s16 orbitRadius;
    u8 unknownCA2[2];
    u8 orbitSpeed;
    s8 orbitDirection; /* 1 or -1; flips at random while circling */
    u8 orbitHeading;   /* the direction the orbit center drifts (toward the player) */
    u8 twinShadowActive;
    u8 twinStartAngle; /* read when the twin spins away; no writer found, so always 0 */
    u8 orbitAngle;
    u8 unknownCAA;
    u8 twinFlags; /* enum AxeTwinFlag */
    u8 twinShadow[0x40];
    struct ContactCollider extraAttack[2]; /* the axe actor's own pairs (Axe_InitColliders) */
    struct ContactCollider extraBody[2];
    u8 trailAngleDecay, returningTrailSpeed; /* keyword 'O' */
    u8 delay;
    u8 turnStep;
    u8 relocationDelay;
    u8 twinSplitFrames; /* keyword 'O' sixth value (default 30) */
    u8 unknownE42[2];
    u16 nextTrail;   /* the trail slot the next afterimage uses */
    u16 trailSpacing; /* frames between afterimages */
    s32 halfHealth; /* health / 2: at or below, the twin attack and the faster pace */
    u32 flags; /* enum AxeFlag; kept in base.saved.privateFlags across a route reset */
    u8 unknownE50[6];
    u16 distance;
    u16 groundHeight;
    /* The nine-point route of Axe_FollowDeceleratingRoute and Axe_FollowAcceleratingRoute; no
     * writer of routePoints was found in this tree (low confidence that they run). */
    u16 routeSpeed;
    struct ContactPosition routePoints[9];
    u8 routePointIndex;
    u8 unknownEA5[3];
    u16 curveTime; /* 0..1024 along the movement curve, +128 per step */
    u8 hoverPhase; /* index into the sine table for the hover bob, +2 per frame */
    u8 hoverEnabled;
    s16 curve;
    u8 acceleration;
    u8 easeFrames; /* frames left in an eased move: each step covers distance / easeFrames */
    u8 reactionCount; /* hits taken in a row; past 2 the axe answers (capped at 3) */
    u8 shakeFrames; /* frames of camera shake left (Axe_UpdateScreenShake) */
    u8 shakeStrength;
    u8 unknownEB3; /* cleared when the lunge starts; no reader found */
    u16 threeQuarterHealth; /* health - health / 4: at or below, the lunge and the throw */
    s16 routeId;
    u16 attackCooldowns[4]; /* counted down each frame (Axe_TickCooldowns) */
    u16 attackDelays[4];    /* what a cooldown restarts from */
    u8 recentRoutePoints[3];
    u8 recentRoutePointIndex;
    u8 unknownECC[2];
    /* The attack flash (Axe_UpdateAttackFlash): color 1 of the flash palette steps through four
     * levels every ten frames. The requests are set by the attacks and taken by the flash. */
    u8 flashTimer;
    s8 flashLevel;
    u8 flashStartRequest;
    u8 flashStopRequest; /* jump to full brightness, then fade out */
    u8 sparkStep;
    u8 savedAngle;
    u16 reactionHoldTimer; /* while set, reactionFlags 0x20 is held (Axe_UpdateDamageSpin) */
    u8 flashResetRequest; /* fade out from the current level (set when the axe is hit) */
    u8 variant;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    struct ContactPosition curveStart, curveEnd; /* the movement curve's endpoints */
    struct ContactPosition driftMotion; /* added to the body motion, halved every 4 frames */
    union {
        struct ContactPosition collision;
        struct ContactPosition world;
    } target;
};
typedef char AxeSize[(sizeof(struct Axe) == 0xF24) ? 1 : -1];

#endif // GUARD_AXE_H

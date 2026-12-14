#ifndef GUARD_PLAYER_H
#define GUARD_PLAYER_H

#include "global.h"
#include "engine/input.h"
#include "player/slots.h"
#include "link/session/link_player_configuration.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/contact_position.h"
#include "engine/video/display_sequence.h"
#include "effects/projectiles/contact_swarm_sprite.h"
#include "scene/actor/scene_event_types.h"
#include "monsters/axe/directional_sprite_state.h"
#include "player/converging_effect_state.h"
#include "engine/task.h"
#include "engine/video/anim_sprite.h"
#include "scene/collision/contact_collider.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/terrain/surface_track.h"

enum {
    PLAYER_DIAGONAL_PROBE_OFFSET = 30,
    PLAYER_TURN_PROBE_DISTANCE = 100
};

/* Who drives the player (kind, 0x1C). Measured: 1 in the field, 2 in a story cutscene
 * (bank save 0009), 4 after a defeat (bank save 0012). */
enum PlayerKind {
    PLAYER_KIND_CONTROLLED = 1,
    PLAYER_KIND_SCRIPTED = 2,
    PLAYER_KIND_DEFEATED = 4,
};

/* Player.actionMode: who the player is and which trance is active. Set from the scene script's
 * 'k' value or gGameState->form when the player is created (Player_InitActionMode), later
 * through the modeChangePending latch. Measured (ShinBok2): L with a full trance gauge and
 * actionRequest.kind 2 enters state 0x0A, then mode 1 (Black Django, screenshots); with
 * actionRequest.kind 1 it enters state 0x0B, then mode 2 (Sol Django, screenshots). Mode 6 is
 * Sabata: the dialogue speaker for PLAYER is SABATA in that form (TextState_GetPlayerSpeakerLabel),
 * and bank save 0001 (the intro after Vanargand) plays him with actionMode 6.
 * Modes 3, 4 and 5 are tested by objects and cues but never installed in single player: states
 * 0x0D and 0x0E request 3 and 4, and Player_ApplyLatchedActionMode installs 1 for any request
 * above 2 (measured: requests 3, 4 and 5 all gave mode 1); only link play installs 4
 * (Player_InitActionCallback). They are left as numbers. */
enum PlayerActionMode {
    PLAYER_MODE_NORMAL = 0,
    PLAYER_MODE_DARK_TRANCE = 1,
    PLAYER_MODE_SOL_TRANCE = 2,
    PLAYER_MODE_SABATA = 6
};

/* Player.controlFlags: cleared every frame by Player_ResetStatus, set by the current state
 * (Player_AddControlFlags) and applied by Player_ApplyControlPresentation. */
enum PlayerControlFlag {
    PLAYER_CONTROL_HIDE_SPRITE = 0x1,      /* the body animation is hidden */
    PLAYER_CONTROL_BLINK = 0x2,            /* the body sprite skips odd palette phases (flicker) */
    PLAYER_CONTROL_HIDE_SHADOW = 0x4,      /* no actor shadow (also hidden while !shadowEnabled) */
    PLAYER_CONTROL_SUSPEND_COLLIDER = 0x8, /* body collider flag 4 set and left where it was */
    PLAYER_CONTROL_IGNORE_TERRAIN = 0x10,  /* the body moves without a terrain probe */
    PLAYER_CONTROL_SHOW_SECONDARY = 0x40, /* the secondary drawable (secondaryDrawFlags) is shown */
    PLAYER_CONTROL_SHOW_ACTION_DISPLAY = 0x100 /* the action display sprite is shown */
};

/* Body colliders use a fixed defense in both setup and hit resolution. */
#define PLAYER_BODY_DEFENSE 0

/*
 * The player actor. gPlayers holds four pointers (one per player slot; slot 0 is the local
 * player, the other slots are used by the multiplayer code, guess). Built from the offsets seen
 * across src/ (partial views in src/fn/*.c); unknown ranges are u8 unkXXX[N]. Names are
 * provisional.
 */
/* The L-button action selected in the pause menu (Player_SelectRequestedActionMode): kind 0
 * dashes (state 2), 1 starts the Sol Trance (state 0x0B), 2 the Dark Trance (state 0x0A),
 * 3 places a pile trap (state 0x13). Kinds 1 and 2 measured (ShinBok2 holds 2). */
struct PlayerActionRequest {
    s8 kind;
    u8 enabled, latched, duration, blocked;
};

/* The block at Player::actionFlagState (0x32C), rebuilt from the equipped items by
 * PlayerAction_RefreshFlagState (tentative). */
struct EquipmentFlagState {
    u8 flags[4];             /* 0x32C: refreshed after action modifiers */
    u16 movementLoadPercent; /* 0x330: reduces base movement speed (tentative) */
    u16 bonus[3];            /* 0x332: copied to menu panel +0x48B0 (tentative) */
    u32 collisionFlags;      /* 0x338: combined with the current collision category. */
};

struct PlayerIndexedAction {
    u8 unknown0, duration, unknown2, unknown3;
};

struct PlayerActionDescriptor {
    u8 kind, displaySelection, unknown2, duration;
    u32 unknown4[2];
    struct {
        u8 kind, unknown1[3];
    } modifiers[2]; /* 0x0C: applied by Player_BuildActionModifiers (tentative) */
    u8 unknown14;
    u8 comboRecord; /* 0x15: record of the weapon combo table (tentative) */
    u8 unknown16[0xA];
};

struct PlayerActionEntry {
    u8 kind, unknown1;
    u16 remainingCharge;
};
struct PlayerCollider {
    u8 unknown0[6];
    u16 flags;
    u8 unknown8[0x36];
    u16 cost; /* 0x3E: contact cost, cleared when restoring a linked player */
};

struct PlayerStatModifierContext {
    u8 unknown0[0x2C];
    u8 actionPalette[0x1C]; /* owner + 0xB70: palette-bank animation data for the action (tentative) */
    struct ContactCollider attackCollider; /* owner + 0xB8C: action contact collider */
    struct ContactPosition
        contactDestination;                /* owner + 0xBE0: moving point of the attack motion */
    struct ContactPosition contactOrigin;  /* owner + 0xBE8 */
    struct PlayerActionEntry *actionEntry; /* owner + 0xBF0: descriptor source */
    u8 actionKind;                         /* owner + 0xBF4 */
    u8 statBOverrideEnabled;               /* owner + 0xBF5 */
    u8 bufferedAttack; /* owner + 0xBF6: queues an attack restart during release */
    u8 unknownB3;
    u16 actionDuration, actionPhase, actionTimer; /* owner + 0xBF8 */
    u16 contactParameter;                         /* owner + 0xBFE */
    /* Attack motion (tentative): wait windupFrames, move for swingFrames at motionSpeed
       (angle step per frame), then hold the collider for holdFrames; contactTimer counts. */
    u16 motionSpeed; /* owner + 0xC00 */
    u16 attackAnimation; /* owner + 0xC02: slash animation variant (tentative) */
    u16 swingFrames;    /* owner + 0xC04 */
    u16 holdFrames;     /* owner + 0xC06 */
    u16 windupFrames;   /* owner + 0xC08 */
    u16 contactTimer;   /* owner + 0xC0A */
    u8 contactHeading;   /* owner + 0xC0C */
    s8 savedActionIndex; /* owner + 0xC0D: snapshot from Player_GetActionIndex (tentative) */
    u8 unknownCA;
    u8 chargeTier;      /* owner + 0xC0F: charge attacks select tiers zero through two */
    u16 chargeDuration; /* owner + 0xC10: initialized to 60 by attached attack setup */
    u16 chargeSparkTimer; /* owner + 0xC12: charge emits a spark every fifteen ticks (tentative) */
    u8 unknownD0;
    u8 unknownD1; /* owner + 0xC15: cleared by action modifier kind 1 (tentative) */
    s16 powerBonus; /* owner + 0xC16: added to duration-based action power (tentative) */
    u8 statBOverrideMode;            /* owner + 0xC18: seven selects GameState stat B */
    u8 thresholdSatisfied;           /* owner + 0xC19, tentative */
    s16 previousAnimation;           /* owner + 0xC1A: -1 requests a fresh attack animation */
    u8 actionSelectionDisplay[0x50]; /* owner +0xC1C: configured by 0814DE0C */
    u8 unknown128[8];
    s32 attachedEntry;              /* owner + 0xC74: negative means absent */
    /* owner + 0xC78: each modifier receives the value after the previous one. */
    s32 (*statModifierCallbacks[3])(struct PlayerStatModifierContext *context, s32 value);
};

struct PlayerColliderVector {
    s32 x : 16, y : 16, z : 16;
};

struct PlayerCueCollider {
    u8 unknown0[0x34];
    u32 primaryMask, flags;  /* 0x34, 0x38: contact categories */
    u16 power, appliedPower; /* 0x3C, 0x3E */
    u8 unknown40[2];
    u8 direction; /* 0x42: quantized facing angle */
    u8 reaction;  /* 0x43: primary, secondary or default category */
    u8 unknown44[0x10];
    struct DisplaySequenceState sequence; /* player +0x3FC: alternate drawable playback */
    const void *setupResource, *sideResource, *alternateResource;
};

struct PlayerCuePacket {
    u16 id;
    u8 receiverKind, trigger;
    u16 unknown4;
    u8 kind, argumentCount;
    u16 arguments[16]; /* occupies the actor's complete 0x28-byte message buffer */
};

struct PlayerVisualObject {
    u8 unknown0[6];
    u16 resource;
    u8 unknown8[4];
    const u16 *palette;
};

struct PlayerEffectCoordinates {
    u16 x, y, z, unused;
};
union PlayerEffectPosition {
    struct ContactPosition coordinates;
    struct PlayerEffectCoordinates unsignedCoordinates;
    u32 words[2];
};

/* Small effect drawable, used by all three player effect controllers. */
struct PlayerEffectSprite {
    u32 flags;
    u8 unknown4[0xb];
    u8 mode, size;
    u8 unknown11[7];
    union PlayerEffectPosition position;
    u8 unknown20[8];
};
struct PlayerTimedEffect {
    struct PlayerEffectSprite sprite;
    u8 active, ticks, baseFrame, unknown2b;
};
struct PlayerOrbitingSpriteState {
    struct PlayerEffectSprite sprite;
    u8 active, ticks;
    u8 unknown2a[2];
};
struct PlayerDirectionalEffect {
    struct PlayerEffectSprite sprite;
    u8 unknown28[0x3c];
    u8 active;
    u8 unknown65[3];
};
/* Opaque particle drawable; the player owns six (tentative). */
struct PlayerParticleSlot {
    u8 unknown0[0x34];
};
struct PlayerAuxiliaryDrawable {
    struct ContactSwarmSprite sprite;
    u8 unknown2C[0x14];
};
/* Animation and sound ids of the charged attacks (provisional names). */
#define PLAYER_ANIM_CHARGE_READY 0x23
#define PLAYER_ANIM_CHARGE_HOLD 0x24
#define PLAYER_ANIM_CHARGE_FIRE 0x25
#define SOUND_PLAYER_CHARGE_NO_ENERGY 0xD5
#define SOUND_PLAYER_CHARGE_START 0x1F7
#define SOUND_PLAYER_CHARGE_BUILD 0x1F8
#define SOUND_PLAYER_CHARGE_COMPLETE 0x1F9
#define PLAYER_FLASH_PALETTE 0x16E
#define PLAYER_CHARGE_FLASH_PALETTE 0x16F
#define SOUND_PLAYER_SPIN_ATTACK_RELEASE 0x2E9
#define SOUND_PLAYER_SPIN_ATTACK_SPIN 0x57C

struct Player {
    struct Task task;
    s32 slot;        /* 0x18: compared with local link player index */
    u32 kind;        /* 0x1C: enum PlayerKind */
    u32 statusFlags; /* 0x20: busy bits, 0x100000: cannot interact (guess) */
    /* 0x24: the player's scene body, the same SceneActorBody every scene actor carries
     * (SceneBody_Init from Player_InitBodyFromScript). For the player, body.id is the tag of its
     * collider and stimuli, body.mode is the player index (gPlayers[body.mode] == player),
     * body.direction the facing as a byte angle (one of 8 directions; measured in the Hresvelgr
     * fight, it follows the walking direction), body.motion the per-frame velocity,
     * body.movementProbe the surface track the body moves on (normally &surface; a moving
     * platform or a named object lends its own while it carries the player), body.sprite the
     * visual state and body.keyframeDisplay the animation drawn at the body position. */
    struct SceneActorBody body;
    u8 animationData[0x20];               /* 0x6C: keyframe resource */
    struct AnimSprite animation;          /* 0x8C: body sprite and its keyframe playback */
    struct AnimSprite secondaryAnimation; /* 0xEC: alternate keyframe channel */
    u32 secondaryDrawFlags;                     /* 0x14C: bit zero follows reset flag one */
    u8 unk150[3];
    u8 secondaryPriority;
    u8 secondaryScaleX, secondaryScaleY; /* cue drawable scale channels */
    u8 unk156[0x12];
    struct ContactPosition colliderPosition; /* 0x168 */
    u8 unk170[8];
    struct PlayerVisualObject *visualObject; /* 0x178 */
    u8 unk17C[0x54];
    struct PlayerAuxiliaryDrawable auxiliarySprite[1]; /* 0x1D0: removed by player destructor */
    u8 unk210[8];
    struct DisplaySequenceState auxiliarySequence;
    u32 auxiliarySequenceEnded;
    const void *auxiliaryResource;
    struct PlayerCollider collider; /* 0x230: embedded collider, extent bounded by directionFrame */
    u16 directionFrame;             /* 0x270: reset by forced direction setup */
    u8 savedHeading;                /* 0x272: snapshot of GameState heading byte (tentative) */
    u8 unk273;
    u16 positionResetValue; /* 0x274 */
    u8 resetFlags;          /* 0x276: bit one cleared by player reset */
    u8 unk277[0xD];
    /* 0x284: the terrain cell under the player, updated as the body moves (the body's
     * movementProbe points here). shape selects the asymmetric X/Z velocity scaling on slopes;
     * blocked bit zero enables facing-dependent movement. */
    struct SurfaceTrack surface;
    u16 trapProbeKind; /* 0x294: terrain probe event kind from the actor body ID */
    u8 trapProbeUnknown2, trapProbeCount;
    struct ContactPosition *trackedPosition; /* 0x298 */
    u8 unk29C[0x4C];
    u8 contactListNode
        [0x10]; /* 0x2E8: a struct SceneActorContactNode (scene_actor_contacts.h; not included here, it pulls in engine.h) */
    struct SceneMessageReceiver cueReceiver; /* 0x2F8 */
    struct EquipmentFlagState equipmentState; /* 0x32C */
    struct PlayerActionRequest actionRequest; /* 0x33C: kinds 6 through 11 qualify for the stat threshold */
    const struct LinkPlayerConfiguration *actionConfig; /* 0x344 */
    const struct RuntimePadState *inputKeys; /* 0x348 */
    u16 directionHistory[10]; /* 0x34C: signed samples; 0xFFFF means absent (read through s16) */
    u16 basePalette[16];      /* 0x360: actor palette before blending */
    u16 workPalette[16];      /* 0x380: blended palette bound to the active drawable */
    u16 animationIndex;       /* 0x3A0: selected base keyframe index */
    u8 heading, side;         /* 0x3A2: folded direction and side */
    u8 facing;                /* (guess) direction index */
    u8 unk3A5[2];
    u8 cueColliderPhase;                  /* 0x3A7: collider setup phase (tentative) */
    struct PlayerCueCollider cueCollider; /* 0x3A8 */
    u8 actionMode; /* 0x418: enum PlayerActionMode */
    u8 unk419;
    u16 controlFlags;    /* 0x41A: enum PlayerControlFlag, rebuilt every frame */
    u16 derivedStats[3]; /* 0x41C: capped at 120 by 0813B4C8 */
    u8 unk422[2];
    u16 life, maxLife;     /* 0x424 */
    u16 energy, maxEnergy; /* 0x428 */
    /* 0x42C: the trance gauge (TRC). tranceCharge counts to 1000 outside a trance and tranceCells
     * is the number of the ten gauge cells it fills; entering a trance (L) empties both and sets
     * tranceTime to 4000, which falls by 3 a frame while the HUD shows tranceTime / 400 cells
     * (measured, ShinBok2). */
    u16 tranceCharge, tranceCells, tranceTime;
    u8 unk432[2];  /* 0x432: pending action mode and its valid flag, consumed by 08156FE0. */
    u16 statScale; /* 0x434: initialized to 64 by 0813B67C */
    u8 unk436[0xC];
    u16 pendingDamage; /* 0x442: largest contact plus periodic losses, cleared after applying to life. */
    u32 statBonusFlags; /* 0x444: bit 27 also charges one point every 15 ticks. */
    u32 actionFlags;      /* bit 4: items always visible (guess) */
    u32 actionStateFlags; /* 0x44C: bit 4 marks mode three (tentative) */
    u8 cueDefenses[6];    /* 0x450: six contact-category reductions (tentative) */
    u8 unk456;
    /* 0x457: the action state, its phase and the frames spent in it (Player_SetState).
     * Measured (ShinBok2 save, field): 0 standing, 1 walking, 3 a B swing (phases 0-5; held B
     * stays in phase 1 until release), 7 after tapping A (phases 1-4), 0x0A after L (Dark Trance;
     * phases 1, 2, 4), 0x0B after L with the Sol Trance selected (phases 1, 2, 4), 0x0C after B (phases 0-5) or
     * A (phases 3-4) in actionMode 1. State 6 selects a
     * forced cue parameter. */
    u8 state;
    u8 statePhase;
    u8 unk459;
    u16 stateFrame;
    u8 stateEntered; /* 0x45C: set by Player_EnterState, cleared by Player_ConsumeStateEntry */
    u8 tranceUnlimited;         /* 0x45D: 1 keeps tranceTime at 4000 and the gauge full */
    u8 movementStatTimer;       /* 0x45E: cycles through 0..60 */
    u8 historyDirectionMode;    /* 0x45F: 1 selects direction from history */
    u8 actionRequestRestricted; /* 0x460: rejects action requests one and two */
    u8 recoilEffectCount; /* 0x461: frames of terrain recoil effects (provisional) */
    u8 unk462[2];
    /* 0x464: a requested change of actionMode, applied on the next update by
     * Player_ApplyLatchedActionMode (measured: poking 1, 1 set actionMode to 1 two frames later). */
    u8 modeChangePending, pendingActionMode;
    u8 colliderHeightOffset; /* 0x466: added to the spiral collider Y position. */
    u8 colliderHeightTarget,
        colliderHeightRetargetTimer; /* 0x467: hover target and frames until resampling */
    u8 directionHold; /* 0x469: frames before the wavering walk picks a new direction (tentative) */
    u8 footstepSide;  /* 0x46A: alternates the walking effect and sound */
    u8 movementMode46B;
    u8 unk46C[6];
    u8 timedEventSlot; /* 0x472: index into GameState counters620/counters628 */
    u8 unk473;
    u16 tetherStatusFlags,
        tetherStatusTag; /* 0x474: compared with TetherActor statusFlags/statusTag */
    u8 terrainClampApplied, terrainClampBlocked; /* 0x478 */
    u8 terrainRecoveryPhase, terrainRecoveryActive;
    struct ContactPosition *terrainTarget;    /* 0x47C */
    struct ContactPosition terrainCellCenter; /* 0x480 */
    u8 actionPhase488, actionActive489;
    u8 unk48A[2];
    u8 movementVelocityLocked; /* 0x48C: suppresses velocity recalculation */
    u8 lockedSoundPlayed, lockedSoundTimer; /* 0x48D: cue played after one frame without contact */
    u8 lockedFacing;                        /* 0x48F: facing used while movementVelocityLocked */
    struct ContactPosition lockedVelocity;  /* 0x490: velocity kept while movementVelocityLocked */
    struct ContactPosition
        resourceStationPosition; /* 0x498: copied by Player_BeginResourceStationInteraction */
    u16 resourceStationFacing;   /* 0x4A0 */
    u16 burstParameter;          /* 0x4A2: passed to ActionFlashBurst_Create. */
    u8 actionFourEnabled;        /* 0x4A4: permits action 4 in modes 0, 1 and 6 (tentative) */
    u8 coordinateAxis;           /* 0x4A5: 1/5 select X, other values select Z (tentative) */
    u16 unk4A6;                  /* 0x4A6: frames spent pushing toward a ledge (tentative) */
    struct ContactPosition cameraTarget;              /* 0x4A8: blended focus position */
    s16 cameraOffsetX, cameraOffsetY, cameraOffsetZ;  /* 0x4B0 */
    s16 cameraOffsetActive;                           /* 0x4B6 */
    u8 cameraOffsetUpdateState, cameraInputProcessed; /* 0x4B8: tentative */
    u8 contactSpecial;                                /* 0x4BA: special collision reaction */
    u8 unk4BB;
    u16 interactionResetCounter; /* 0x4BC: cleared before interaction mode 0x17 */
    u8 positionResetState;       /* 0x4BE */
    u8 unk4BF[3];
    u16 contactActionTag; /* 0x4C2: terrain recovery sets 0x191 */
    u8 unk4C4[2];
    u16 terrainDamageTimer;      /* 0x4C6: frames accumulated under a terrain modifier. */
    u16 actionAccumulator;       /* 0x4C8: wraps by 100 and triggers Player_EmitPeriodicEffect */
    u16 particleIntervalCounter; /* 0x4CA: periodic particle emission */
    u8 unk4CC[2];
    u16 lifePowerTimer; /* 0x4CE: ticks toward the next life drain from effect 86. */
    u16 particleCadenceCounter;                   /* 0x4D0: emits a particle after fifteen ticks */
    u16 contactMagnitude, contactDirection;       /* 0x4D2: deferred collision response */
    u16 positionResetRequested;                   /* 0x4D6: request flag, tentative */
    u16 positionResetTimer, positionResetCounter; /* 0x4D8 */
    u8 unk4DC[4];
    u8 cueVariant; /* 0x4E0: copied by 0815B404, tentative */
    u8 unk4E1[2];
    u8 gateCount; /* 0x4E3: cell gates the player is inside (CellGate) */
    u8 unk4E4[2];
    u16 formCueParameterA;      /* 0x4E6: set to 6 for form two, cleared when its cue exits. */
    u16 terrainRecoveryCounter; /* 0x4E8: vertical scale during scripted cues */
    u16 formCueParameterB;      /* 0x4EA: paired with formCueParameterA. */
    u16 actionCountdown;        /* 0x4EC: mode phase subtracts thirty per update */
    u8 actionEighteenEnabled;   /* 0x4EE: selects phase one and refreshes action parameters */
    u8 unk4EF;
    u8 dashSpeed, dashDuration; /* 0x4F0: timed resource dash */
    u8 movementRequestAnimated; /* 0x4F2: inverse of immediate movement flag */
    s8 controlSlot;             /* 0x4F3: SceneActorControl slot on the player, -1 when none */
    u8 facingChangeEffects;     /* 0x4F4: bits zero/one enable/select facing cue */
    u8 savedEffectTick;         /* 0x4F5 */
    u8 movementSpeedReduction;  /* 0x4F6 */
    u8 unk4F7;
    u16 chargeCounter; /* 0x4F8 (tentative) */
    u8 unk4FA[3];
    u8 chargeSoundActive; /* 0x4FD (tentative) */
    u8 unk4FE[2];
    u8 inputHistory[0x20];      /* 0x500: one byte per frame, newest first */
    u16 interactionPromptFlags; /* 0x520: bits OR'd in by ControlPanel based on interactionPromptCategory (tentative) */
    u16 displaySegmentCount; /* 0x522: input hits in the 32-frame history, clamped to seven for display. */
    u16 indicatorUpdateRate; /* 0x524: player input animation rate, used as the control panel phase divisor. */
    u16 unk526;
    u16 cueRemaining, cueElapsed, cueRequired;
    u16 actionAccumulatorBlocked; /* 0x52E: nonzero prevents accumulation */
    u16 scriptStatus[2];          /* 0x530: script keyword s selects a nonzero status */
    u16 sceneMode;                /* (guess) */
    u16 unk536;
    u16 active;        /* (guess) */
    u8 contactCounted; /* 0x53A: threshold counter latch (tentative) */
    u8 contactThresholdPending,
        contactThresholdReady; /* 0x53B: two-stage threshold event latch (tentative) */
    u8 contactCueDuration;     /* 0x53D: threshold cue duration */
    u8 unk53E[2];
    struct ContactPosition
        savedLinkPosition; /* 0x540: set by the linked-player initialization script */
    u8 savedLinkFacing;
    s8 unk549; /* 0x549: slot whose position script runs, negative when none (tentative) */
    u8 catalogSavedOption; /* 0x54A: menu option copied when scriptStatus[1] is zero (tentative) */
    u8 linkPositionRestored; /* 0x54B: set after restoring the linked player */
    u8 unk54C[2];
    u16 lastContactFlags;
    u32 lastContactRewardFlags;
    u8 unk554[0x24];
    u16 interactionPromptCategory; /* 0x578: selects which bit ControlPanel ORs into interactionPromptFlags (tentative) */
    u8 unk57A[0x58C - 0x57A];
    void (*triggerAnimationCallback)(struct Player *); /* 0x58C */
    struct ContactPosition cueDestination;
    u16 recoilSpeed;             /* 0x598: decays by three quarters per update */
    u8 animationBranchRequested; /* 0x59A: selects phase one in 081502AC */
    u8 cuePhase;                 /* 0x59B: reset by cue-seven mode two (tentative) */
    u8 scriptedEntered;          /* 0x59C: set by Player_BeginScriptedControl */
    s8 targetFacing;             /* 0x59D: shortest-turn target in 0814FA10 */
    u8 scriptedCueResult; /* 0x59E: cue completion kind; also cleared by Player_BeginScriptedControl */
    u8 cueAcknowledgementPending;
    u8 unk5A0;
    u8 cueParticlesEnabled, cueParticleFrame;
    u8 pendingAnimationTrigger; /* 0x5A3: consumed by 0814F90C */
    u32 cueParameter;           /* 0x5A4: forwarded cue parameter / completion script */
    u8 unk5A8[0x10];
    u8 effectGroup; /* 0x5B8: scene effect group context */
    u8 movementModifierKind, unknown5BA, movementModifierActive; /* 0x5B9: tentative */
    u8 unk5BC[4];
    struct ContactPosition *visualPosition;
    u8 unk5C4[0x6F0 - 0x5C4];
    struct ContactPosition effectPosition; /* 0x6F0 */
    u16 effectOffsetX, effectOffsetY,
        effectOffsetZ; /* 0x6F8: effectPosition = body position + offset */
    u8 unk6FE[2];
    u8 shadow[0x40];  /* 0x700: actor shadow state */
    u8 shadowEnabled; /* 0x740: Player_EnableShadow / Player_DisableShadow (Ratatosk); 1 after reset */
    u8 unk741[3];
    /* Three small sprite effects, each after the graphics it draws from:
     * the timed effect (Player_InitTimedEffect, HiddenEffect_StartAtPosition), the pair of
     * direction-dependent sprites shown on frames that request them (Player_UpdateObjectPush sets
     * directionalPairRequested; Player_UpdateDirectionalEffectPair) and the effect that circles the
     * player while scriptStatus[1] is set (Player_UpdateOrbitingEffect). */
    void *timedEffectGraphics;                    /* 0x744 */
    struct PlayerTimedEffect timedEffect;         /* 0x748 */
    void *directionalPairGraphics;                /* 0x774 */
    struct PlayerEffectSprite directionalPair[2]; /* 0x778 */
    u8 directionalPairRequested, directionalPairTicks;
    u8 unk7CA[2];
    void *orbitingEffectGraphics;                        /* 0x7CC */
    struct PlayerOrbitingSpriteState orbitingEffect;     /* 0x7D0 */
    struct DirectionalSpriteEffect directionalEffect[1]; /* 0x7FC */
    void *directionalEffectCallback;                     /* 0x864 */
    u8 unk868[8];
    struct PlayerParticleSlot particleSlots[6];     /* 0x870 */
    struct ConvergingEffectState convergingEffects; /* 0x9A8 */
    struct ContactPosition actionOrigin;            /* 0xA80: offset copy of position (tentative) */
    u32 unkA88[1]; /* cue particle pool handle; array keeps existing storage users */
    struct ContactPosition movementStart, movementDestination; /* 0xA8C, 0xA94 */
    u16 movementDuration;                                      /* 0xA9C */
    u16 cueSpeed;                                              /* 0xA9E */
    u8 targetOrbitAngle; /* 0xAA0: circling angle of the target motion (tentative) */
    u8 unkAA1[0xD];
    u16 actionResetCounter;  /* 0xAAE: reset when starting a variant action (tentative) */
    u16 menuStatusValues[8]; /* 0xAB0: panel selects indices 0, 2 or 6 (tentative) */
    u8 unkAC0[2];
    u16 baseSpriteResource, savedSpriteResource; /* 0xAC2 */
    u8 unkAC6[2];
    u8 baseActionVariant; /* 0xAC8: copied to actionVariant */
    u8 actionVariant;     /* 0xAC9: zero or saved action index plus one (tentative) */
    u16 savedVisualMode;  /* 0xACA */
    s16 visualFlashTimer; /* 0xACC */
    u16 scriptFlashTimer, contactFlashTimer;
    u16 movementRequestParameter, movementRequestScale;  /* 0xAD2: tentative */
    u16 actionEighteenParameter, actionEighteenDuration; /* 0xAD6: tentative */
    u16 actionRequestHold, actionRequestTimer;           /* 0xADA */
    u8 unkADE[6];
    u16 visualEffectMode;
    u8 unkAE6[2];
    struct ContactPosition movementRequestTarget; /* 0xAE8 */
    u8 unkAF0;
    u8 actionRequestState;   /* 0xAF1 */
    u16 visualSlowdownTimer; /* 0xAF2: also lowers the orbiting background (OrbitBackground) */
    u8 effectModes[4], effectCounters[4]; /* 0xAF4: per-channel effect reset state */
    u16 effectLimits[4];
    void *scriptedAttachment;        /* 0xB04: descriptor-driven attachment, tentative */
    u8 scriptedAttachmentDescriptor; /* 0xB08 */
    u8 unkB09;
    u16 scriptedAttachmentCounter; /* 0xB0A */
    struct PlayerCuePacket cuePacket;
    u16 eventFlags; /* +0xB34 */
    u8 unkB36[2];
    u32 completionProcedure;                              /* +0xB38 */
    s32 eventProcedure;                                   /* 0xB3C */
    void *actionRequestEffect;                            /* 0xB40 */
    struct PlayerStatModifierContext statModifierContext; /* 0xB44: callback context */
    void *actionDisplay;           /* 0xC84: receives descriptor display selection */
    void (*actionCallback)(void);  /* 0xC88 */
    void *flagCallbacks[3];        /* 0xC8C: callback results combined with OR (tentative) */
    void *contactCostCallbacks[3]; /* 0xC98: additional contact cost callbacks */
    void *updateCallback;          /* 0xCA4: called with the player each update */
    void (*pendingCallback)(struct Player *); /* +0xCA8: consumed once */
};

#endif

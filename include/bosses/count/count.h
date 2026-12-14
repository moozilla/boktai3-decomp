#ifndef GUARD_BOSSES_COUNT_COUNT_H
#define GUARD_BOSSES_COUNT_COUNT_H

#include "bosses/boss_actor.h"
#include "effects/shadows/scaled_shadow_types.h"
#include "engine/video/anim_sprite.h"
#include "link/serial/polar_interpolation.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/camera/camera_tracking.h"
#include "scene/collision/contact_collider.h"

struct ContactActorPool;
struct ContactSwarm;
struct BackgroundFlashController;

/* The Count: one task of 0xA10 bytes (Count_Create, boss slot 0). The first 0x174 bytes are the
 * boss base (include/bosses/boss_actor.h); the shared boss code passes the block around as a
 * `struct StateActor *`, so the Count's handlers take that pointer and read the base through it
 * and their own members through `struct Count`. docs/bosses/count.md explains the fight.
 * Names are provisional where a comment says "tentative". */

/* The moves (base actionState), in the order of sCountMoveHandlers (Count_StartRequestedMove).
 * A controller step asks for one through actionAnimation; the hit reactions install theirs
 * directly. Each move's update is the CountMove_ function of the same name. */
enum CountMove {
    COUNT_MOVE_NONE,
    COUNT_MOVE_FACE_PLAYER,         /* 1: stand and turn toward the player, four directions */
    COUNT_MOVE_FACE_PLAYER_8,       /* 2: the same in eight directions */
    COUNT_MOVE_RISE_OR_LAND,        /* 3: toggle `floating` */
    COUNT_MOVE_GLIDE,               /* 4: glide to snapPosition along `motion` */
    COUNT_MOVE_DRAW_BACK,           /* 5: face the player and back away for 64 frames, before the dash */
    COUNT_MOVE_DASH,                /* 6: charge straight ahead for up to 160 frames */
    COUNT_MOVE_RECOIL_SLIDE,        /* 7 */
    COUNT_MOVE_CHARGE_SLIDE,        /* 8: the slide that ends a dash */
    COUNT_MOVE_GRAB,                /* 9: hold a player and drain health */
    COUNT_MOVE_SWING_LIGHT,         /* 10: after a grab the player did not escape */
    COUNT_MOVE_SWING_HEAVY,         /* 11: after a grab the player escaped */
    COUNT_MOVE_BAT_SHOT,            /* 12: bat shots (CountBats) */
    COUNT_MOVE_IMPACT_HAZARD,       /* 13 */
    COUNT_MOVE_VANISH,              /* 14: fade out, colliders off */
    COUNT_MOVE_HIDDEN,              /* 15: hidden while the bat swarm flies */
    COUNT_MOVE_REAPPEAR,            /* 16: fade back in */
    COUNT_MOVE_FLASH_WINDUP,        /* 17: bat layer over the screen, drains the player */
    COUNT_MOVE_FLASH_PULSE,         /* 18 */
    COUNT_MOVE_FLASH_ALTERNATING,   /* 19 */
    COUNT_MOVE_ROUTE_SHOT,          /* 20 */
    COUNT_MOVE_TRAVEL_SHOT,         /* 21 */
    COUNT_MOVE_HIT_SHRINK,          /* 22: ordinary hit reaction */
    COUNT_MOVE_HIT_KNOCKBACK,       /* 23 */
    COUNT_MOVE_HIT_SWAY,            /* 24: stagger; breaks the guard after a sunlight hit */
    COUNT_MOVE_DEFEAT,              /* 25 */
    COUNT_MOVE_ABSENT,              /* 26: hidden, colliders off (scene presence) */
    COUNT_MOVE_TURN,                /* 27 */
    COUNT_MOVE_TURN_8,              /* 28 */
    COUNT_MOVE_SHAKE_CONTRACT,      /* 29 */
    COUNT_MOVE_SHAKE_EXPAND,        /* 30 */
    COUNT_MOVE_HAZARD_ATTACK,       /* 31 */
    COUNT_MOVE_REST_POSE,           /* 32 */
    COUNT_MOVE_RELEASE_POSE,        /* 33 */
    COUNT_MOVE_SPECIAL_POSE,        /* 34 */
    COUNT_MOVE_ANCHORED,            /* 35 */
    COUNT_MOVE_UNMIRRORED,          /* 36 */
    COUNT_MOVE_BLINK,               /* 37 */
    COUNT_MOVE_FLASH_ALTERNATING_2, /* 38 */
    COUNT_MOVE_SWARM_ATTACK,        /* 39 */
};

/* The controller's modes (base actionMode, Count_UpdateController). Each has one step table,
 * indexed by actionPhase. */
enum CountControllerMode {
    COUNT_MODE_AI,       /* the fight: sCountAiSteps */
    COUNT_MODE_REACTION, /* after a hit: sCountReactionSteps */
    COUNT_MODE_SCRIPT,   /* a scene command (Count_DispatchCommands): sCountScriptSteps */
};

enum CountAiStep {
    COUNT_AI_WAIT,               /* idle recoveryTimer frames, then pick a glide target */
    COUNT_AI_GLIDE,              /* glide there, then Count_SelectAttack */
    COUNT_AI_DRAW_BACK,
    COUNT_AI_DASH,               /* may seize a player into COUNT_AI_GRAB */
    COUNT_AI_RECOIL_SLIDE,
    COUNT_AI_CHARGE_SLIDE,
    COUNT_AI_GRAB,
    COUNT_AI_SWING_LIGHT,
    COUNT_AI_SWING_HEAVY,
    COUNT_AI_BAT_SHOT,
    COUNT_AI_IMPACT_HAZARD,
    COUNT_AI_VANISH_INTO_SWARM,
    COUNT_AI_HIDDEN,
    COUNT_AI_REAPPEAR,
    COUNT_AI_FLASH,
    COUNT_AI_ROUTE_SHOT,
    COUNT_AI_TRAVEL_SHOT,
};

enum CountReactionStep {
    COUNT_REACTION_SHRINK,
    COUNT_REACTION_KNOCKBACK,
    COUNT_REACTION_SWAY,
    COUNT_REACTION_DEFEAT,
};

/* Script steps play one move for a scene command, then consume the command. */
enum CountScriptStep {
    COUNT_SCRIPT_ABSENT,
    COUNT_SCRIPT_FACE_PLAYER,
    COUNT_SCRIPT_FACE_PLAYER_8,
    COUNT_SCRIPT_RISE_OR_LAND,
    COUNT_SCRIPT_TURN,
    COUNT_SCRIPT_TURN_8,
    COUNT_SCRIPT_SHAKE_CONTRACT,
    COUNT_SCRIPT_SHAKE_EXPAND,
    COUNT_SCRIPT_ANCHORED,
    COUNT_SCRIPT_UNMIRRORED,
    COUNT_SCRIPT_DASH,
    COUNT_SCRIPT_REST_POSE,
    COUNT_SCRIPT_RELEASE_POSE,
    COUNT_SCRIPT_SPECIAL_POSE,
    COUNT_SCRIPT_FLASH_WINDUP,
    COUNT_SCRIPT_FLASH_ALTERNATING,
    COUNT_SCRIPT_VANISH,
    COUNT_SCRIPT_HIDDEN,
    COUNT_SCRIPT_REAPPEAR,
    COUNT_SCRIPT_HAZARD_ATTACK,
    COUNT_SCRIPT_BLINK,
    COUNT_SCRIPT_SWARM_ATTACK,
};

/* formFlags (0x3AC), from the script keywords M, T and H. */
enum {
    COUNT_FORM_GUARDED = 1, /* M: alternate animations; sunlight takes him to half health once */
    COUNT_FORM_T = 2,       /* T: no reader found */
    COUNT_FORM_H = 4,       /* H: picks move 19 over 18 in the long recovery */
};

/* Palette blend between the default bank and `resource`, stepped by Count_UpdatePresentation:
 * the blend is amount / 2^shift. */
struct CountPaletteBlend {
    s8 amount;
    u8 descending;
    u8 mode; /* 0 none, 1 toward resource, 2 back, 3 back and forth */
    u8 shift;
    s32 resource; /* a palette bank index */
};

/* A scene command as the Count reads it: struct SceneEventCommand's head and up to three
 * halfword arguments. */
struct CountCommand {
    u16 id;
    u8 receiverKind, trigger;
    u16 unknown4;
    u8 kind, argumentCount;
    s16 arguments[3];
};

struct Count {
    struct BossActor base;
    u8 playerCount;   /* 0x174: script P */
    u8 unknown175;
    u16 contactPower; /* 0x176: script s (2nd); the hit collider's power and extraHealth */
    struct ContactCollider attackCollider;       /* 0x178: hurts the player (InitializeBody) */
    struct ContactCollider hitCollider;          /* 0x1CC: takes the player's hits */
    struct AnimSpriteResource animationResource; /* 0x220 */
    struct AnimSprite animation;                 /* 0x240 */
    struct ScaledShadow shadow;                  /* 0x2A0 */
    struct PolarInterp motion; /* 0x30C: glide; center is the home point (script r) */
    s32 pendingDamage;         /* 0x33C: from the last hit, applied by Count_ApplyPendingDamage */
    u8 pendingSpecialHit;      /* 0x340: the hit carried reaction flag 1 */
    u8 guardBreakHit;          /* 0x341: sunlight took the guarded Count to half health */
    u8 hitAngle;               /* 0x342 */
    u8 floating;               /* 0x343: 1 while risen (COUNT_MOVE_RISE_OR_LAND) */
    s16 hoverHeight, hoverMin, hoverMax, hoverStep; /* 0x344: Count_UpdateHover */
    u16 paletteRestoreTimer;  /* 0x34C: frames until the normal palette returns after a hit */
    u16 invulnerableFrames;   /* 0x34E: copied from the attacker; hits are ignored meanwhile */
    u16 sunBurnCooldown;      /* 0x350: frames between sunlight burns */
    s16 groundHeight;         /* 0x352: the start height; the body floats above it */
    u16 approachFrames;       /* 0x354: duration of the glide */
    u16 recoveryTimer;        /* 0x356: idle frames before the next decision */
    s32 fightKind;            /* 0x358: script B; picks the pattern table and some rules */
    /* 0x35C: script a, twelve values. */
    s16 attackWidth0, attackHeight0, attackDepth0; /* the attack collider on the ground */
    s16 attackWidth1, attackHeight1, attackDepth1; /* and while floating (flag 0x40000) */
    s16 grabHealthAmount;     /* 0x368: drained from the grabbed player (tentative) */
    s16 impactHazardResource; /* 0x36A: passed to AnimatedHazard_Create */
    s16 chargeShotPower;      /* 0x36C */
    s16 contactPoolResource;  /* 0x36E: ContactActorPool_Create */
    s16 flashSourceA, flashSourceB; /* 0x370: BackgroundFlash_Create */
    s16 flashWindupFrames;    /* 0x374: script s (3rd) */
    s16 hitThreshold;         /* 0x376: script s (4th); hits before a stagger */
    s16 routeShotAmount, routeShotKind;    /* 0x378: script C (2nd, 3rd) */
    s16 travelShotPower, travelShotCost;   /* 0x37C: script f */
    s16 contactStatHundredths; /* 0x380: script S */
    u8 windupTremble;           /* 0x382: shakes him during the flash windup; no writer found */
    u8 trackedPlayerEscaped;   /* 0x383: set after enough facing changes in the grab */
    u8 barrierCount;           /* 0x384: 4 at start; Count_DecrementBarrierCount */
    u8 retreatFrames;          /* 0x385: the dying Count's slide back home */
    u8 unknown386[2];
    u32 guardBreakScript;      /* 0x388: script c (3rd); run when the guard breaks */
    struct CountPaletteBlend blend; /* 0x38C */
    u8 grabEnabled;            /* 0x394: the next pattern step may grab */
    s8 trackedPlayer;          /* 0x395: the grabbed player */
    u8 grabStartFacing;        /* 0x396: the grabbed player's facing cue when seized */
    u8 grabLastFacing;
    u8 shakeAngle;             /* 0x398 */
    u8 shakeStrength;
    u8 grabFacingChanges;      /* 0x39A */
    u8 reactionDelay;          /* 0x39B: jitter frames after the anchored and death reactions */
    s32 queuedHeal;            /* 0x39C: Count_QueueHeal */
    s32 queuedDamage;          /* 0x3A0: Count_QueueDamage */
    s32 healthAtContactPool;   /* 0x3A4: health when the contact pool started */
    u32 hitCount;              /* 0x3A8: hits while flag 0x100000 is set */
    u32 formFlags;             /* 0x3AC: COUNT_FORM_* */
    u8 patternRow;             /* 0x3B0 */
    u8 patternColumn;          /* 0x3B1 */
    u16 patternStep;           /* 0x3B2: the current entry of the pattern table */
    u16 previousPatternStep;   /* 0x3B4 */
    u8 attackColliderFloating, previousAttackColliderFloating; /* 0x3B6 */
    u8 ambientParticles;       /* 0x3B8: scene command 17 */
    u8 flashRequest;           /* 0x3B9: 1 alternating, 2 appearing, 3 stop */
    u8 swarmDirection;         /* 0x3BA: scene command 66 */
    u8 unknown3BB;
    u32 queuedFlashFrames;     /* 0x3BC: script C (1st); the next flash's length */
    s32 flashTimer;            /* 0x3C0: frames until the background flash stops */
    u16 paletteDefault[0x100]; /* 0x3C4 */
    u16 paletteNormal[0x100];  /* 0x5C4 */
    u16 paletteSpecial[0x100]; /* 0x7C4 */
    struct ContactPosition snapPosition; /* 0x9C4: the glide target; scene command 12 */
    struct ContactPosition grabPosition; /* 0x9CC: the grabbed player's position */
    struct ContactSwarm *bats;           /* 0x9D4: CountBats */
    struct ContactActorPool *contactPool; /* 0x9D8 */
    struct BackgroundFlashController *backgroundFlash; /* 0x9DC */
    struct CameraTracking camera;        /* 0x9E0 */
};

typedef char CountSizeCheck[sizeof(struct Count) == 0xA10 ? 1 : -1];

static inline void Count_ClearPendingDamage(struct Count *count)
{
    count->pendingDamage = 0;
    count->pendingSpecialHit = 0;
}

/* Start a palette blend toward `resource`: mode 2 starts from the full blend (2^shift, with
 * shift 5 the only one used) and fades back, mode 1 starts from none. */
static inline void Count_StartPaletteBlend(struct Count *count, int mode, int resource, int shift)
{
    count->blend.resource = resource;
    count->blend.mode = mode;
    count->blend.shift = shift;
    if (count->blend.mode == 2) {
        u32 amount = shift == 5 ? 32 : 64;
        count->blend.amount = amount;
    } else if (count->blend.mode == 1)
        count->blend.amount = 0;
}

#endif

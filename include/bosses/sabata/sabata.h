#ifndef GUARD_BOSSES_SABATA_SABATA_H
#define GUARD_BOSSES_SABATA_SABATA_H
#include "bosses/boss_actor.h"
#include "engine/video/anim_sprite.h"
#include "effects/projectiles/projectile_task.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/camera/camera_tracking.h"
#include "scene/collision/contact_collider.h"
#include "scene/terrain/nav_mesh.h"
#include "player/converging_effect_state.h"

/* Sabata: one task of 0xC68 bytes (Sabata_CreateFromScript, boss slot 2). The first 0x174
 * bytes are the boss base (include/bosses/boss_actor.h); the rest is Sabata's own.
 * docs/bosses/sabata.md describes the fight. */

/* The moves (base actionState; table sSabataMoves in Sabata_StartRequestedMove). */
enum SabataMove {
    SABATA_MOVE_NONE,
    SABATA_MOVE_STAND,      /* 1: SabataMove_Stand */
    SABATA_MOVE_SHOOT,      /* 2: up to three projectiles, re-aiming between shots */
    SABATA_MOVE_SPIN,       /* 3: spinning attack, walking to the route's waypoint */
    SABATA_MOVE_DASH,       /* 4: run to the route's waypoint for up to 15 frames */
    SABATA_MOVE_EMOTE,      /* 5: face the player and show emote 1 or 3 (step 6) */
    SABATA_MOVE_EMOTE_2,    /* 6: show emote 2 */
    SABATA_MOVE_SUMMON,     /* 7: raise the bobbing formation, then spin and launch it */
    SABATA_MOVE_FROST,      /* 8: crouch, then breathe frost for 120 frames */
    SABATA_MOVE_STAGGER,    /* 9: slide back along hitDirection at hitSpeed */
    SABATA_MOVE_DAZED,      /* 10: the base's timed status effect, 180 frames */
    SABATA_MOVE_BITTEN,     /* 11: held by Dark Fang (Sabata_OnDamage kind 0), shaking */
    SABATA_MOVE_KNOCKBACK,  /* 12: thrown into the air and landing (Dark Fang release, 3 quick hits,
                             * a stage threshold) */
    SABATA_MOVE_DEFEAT,     /* 13 */
    SABATA_MOVE_TURN,       /* 14: turn to savedFacing (scene command) */
    SABATA_MOVE_CHARGE,     /* 15: palette pulse and converging particles (scene command) */
    SABATA_MOVE_END_CHARGE, /* 16 */
};

/* The controller's modes (base actionMode, Sabata_RunController). */
enum SabataControllerMode {
    SABATA_MODE_AI,       /* the fight: Sabata_SelectStep picks from enum SabataStep */
    SABATA_MODE_REACTION, /* after a hit: enum SabataReactionStep */
    SABATA_MODE_SCRIPT,   /* a scene command or a stage script: enum SabataScriptStep */
};

/* AI steps (base actionPhase in SABATA_MODE_AI; table sSabataSteps). Each runs until it ends
 * with an outcome (Sabata_EndStep) or finishes (Sabata_FinishStep); Sabata_SelectStep then picks
 * the next one from the stage, the step that ended and its outcome. */
enum SabataStep {
    SABATA_STEP_WAIT,           /* 0: stand up to 60 frames */
    SABATA_STEP_SHOOT,          /* 1 */
    SABATA_STEP_SPIN_ATTACK,    /* 2: dash beside the player, then spin */
    SABATA_STEP_PATROL,         /* 3: dash to a random path point, looking around */
    SABATA_STEP_SEARCH,         /* 4: dash to where the player was last seen */
    SABATA_STEP_INVESTIGATE,    /* 5: emote, then dash to the stimulus */
    SABATA_STEP_ALERT,          /* 6: emote; quick turns for the next 600 frames */
    SABATA_STEP_LOOK_AROUND,    /* 7 */
    SABATA_STEP_LAY_HAZARDS,    /* 8: stage 1: run a path, dropping hazards */
    SABATA_STEP_FROST,          /* 9: stage 1 */
    SABATA_STEP_SUMMON,         /* 10: stage 2 */
    SABATA_STEP_RETREAT,        /* 11: dash to a clear point away from the frontal contact */
    SABATA_STEP_STAGGER,        /* 12: after a frontal hit during a spin or a summon */
    SABATA_STEP_DAZED,          /* 13 */
    SABATA_STEP_RELOCATE,       /* 14: dash to a random path point */
};

/* How a step ended (stepOutcome; Sabata_EndStep). */
enum SabataStepOutcome {
    SABATA_OUTCOME_FINISHED,       /* the step ran to its end (Sabata_FinishStep) */
    SABATA_OUTCOME_SAW_PLAYER,     /* Sabata_CanSeePlayer */
    SABATA_OUTCOME_HURT,           /* Sabata_GetHurtKind */
    SABATA_OUTCOME_STIMULUS,       /* Sabata_FindStimulus */
    SABATA_OUTCOME_FRONTAL_CONTACT, /* frontalContact, taken by Sabata_TakeFrontalContact */
};

/* Reaction steps (SABATA_MODE_REACTION; table sSabataReactionSteps). */
enum SabataReactionStep {
    SABATA_REACTION_BITTEN,             /* move 11 */
    SABATA_REACTION_KNOCKBACK,          /* move 12, then back to SABATA_STEP_WAIT */
    SABATA_REACTION_KNOCKBACK_RELOCATE, /* move 12, then SABATA_STEP_RELOCATE */
    SABATA_REACTION_DEFEAT,             /* move 13 */
};

/* Script steps (SABATA_MODE_SCRIPT; table sSabataScriptSteps). */
enum SabataScriptStep {
    SABATA_SCRIPT_STAGE,      /* stand and run the stage's script once */
    SABATA_SCRIPT_TURN,       /* move 14 */
    SABATA_SCRIPT_CHARGE,     /* move 15 */
    SABATA_SCRIPT_END_CHARGE, /* move 16 */
};

/* movementMode: what the moving moves (3 and 4) keep checking while they run. */
enum {
    SABATA_MOVEMENT_FREE = 0,
    SABATA_MOVEMENT_CHASE = 1, /* route to the player (Sabata_RouteToPlayer) */
    SABATA_MOVEMENT_ROUTE = 3, /* route to movementTarget (Sabata_RouteTo) */
};

/* attackFlags: sounds owed to the next move. */
enum {
    SABATA_ATTACK_HURT_DURING_FROST = 1, /* knockback plays the frost-interrupted cry */
    SABATA_ATTACK_HAZARD_RUN = 2,        /* the dash plays the hazard-run sound */
};

struct Sabata {
    struct BossActor base;
    u8 playerCount; /* 0x174: script P */
    u8 unknown175;
    u16 defense; /* 0x176: script s, 4th value; given to SceneActors_SetDamageCallback */
    struct ContactCollider attackCollider; /* 0x178: Sabata_ConfigureAttackCollider aims it */
    /* 0x1CC: takes the player's hits (SabataImpact_OnBodyHit); the base's damageCollider */
    struct ContactCollider bodyCollider;
    /* 0x220: touches near his front (SabataImpact_OnProximityContact) */
    struct ContactCollider proximityCollider;
    /* 0x274: script s, 2nd and 3rd values. Below stageHealth[stage] the next stage begins. */
    u16 stageHealth[2];
    u8 cellObject[0x10];   /* 0x278: CellObject_Init */
    struct NavMeshRoute route; /* 0x288: route.waypoint is where the moving moves head */
    struct AnimSpriteResource animationResource; /* 0x2AC */
    struct AnimSprite graphics;                  /* 0x2CC */
    u8 spinEffect[0xB0]; /* 0x32C: sprite component shown during the spin (SpriteComponent_*) */
    u8 shadow[0x40];     /* 0x3DC */
    void *frostEmitter;  /* 0x41C: struct SabataFrost, move 8 */
    void *emote;         /* 0x420: ActorAttachment over his head (SabataMove_Emote) */
    u8 emoteSet;         /* 0x424 */
    u8 unknown425[3];
    u8 proximityVolume[0x3C]; /* 0x428: ProximityVolume_*, the frost area */
    u32 proximityRewardFlags; /* 0x464: statRewardFlags of the last proximity contact */
    s16 height;               /* 0x468: above the ground during the knockback */
    s16 lastDamage;           /* 0x46A: SabataImpact_OnBodyHit; Sabata_ApplyPendingDamage takes it */
    u32 hitAttributes;        /* 0x46C: reactionFlags of the last hit */
    u8 lightHit;              /* 0x470: the last hit was a light (sun) attack */
    u8 hitDirection;          /* 0x471 */
    u8 hitSpeed;              /* 0x472: knockback and stagger speed */
    u8 impactCount;           /* 0x473: shots fired; spin contacts */
    u8 recentHitCount;        /* 0x474: three hits within 90 frames knock him back */
    u8 framesSinceHit;        /* 0x475 */
    u8 frontalContact;        /* 0x476: a proximity contact within 45 degrees of his facing */
    u8 playerSeen;            /* 0x477: Sabata_CanSeePlayer, each frame */
    struct ContactPosition lastSeenPlayerPosition; /* 0x478 */
    struct ContactPosition stimulusPosition;       /* 0x480: Sabata_FindStimulus */
    struct Task4E01Params projectile;              /* 0x488: SabataMove_Shoot */
    u8 movementMode;   /* 0x4E0: SABATA_MOVEMENT_* */
    u8 unknown4E1;
    u8 targetReached;  /* 0x4E2: set when the waypoint is reached, taken by Sabata_TakeReachedTarget */
    u8 pathId, pointId; /* 0x4E3: the path point he runs to */
    u8 quickTurn;      /* 0x4E5: set while quickTurnTimer runs: patrol turns every 20 frames, not 60 */
    u16 quickTurnTimer; /* 0x4E6: 600 after SABATA_STEP_ALERT */
    /* 0x4E8: the AI step that ended and how; Sabata_SelectStep reads them as one word. */
    u8 stepDone;       /* the step finished (Sabata_FinishStep) */
    u8 lastStep;       /* enum SabataStep */
    u8 stage;          /* 0-2: the fight's stage (stageHealth, stageScripts) */
    u8 stepOutcome;    /* enum SabataStepOutcome */
    s16 paletteRestoreTimer; /* 0x4EC: frames of hit flash left */
    u16 contactHoldoff;      /* 0x4EE: frames the body collider stays off */
    u16 sunDamageCooldown;   /* 0x4F0: 60 after sunlight burns him */
    s16 floorHeight;         /* 0x4F2: script p */
    s16 attackFlags;         /* 0x4F4 */
    s16 pauseClass;          /* 0x4F6: script B; 1 keeps him paused with the engine */
    /* 0x4F8: script a */
    s16 projectilePower;
    s16 spinRadius;
    s16 hazardParameter; /* AnimatedHazard_CreateProximity */
    s16 proximityVolumeParameter;
    s16 summonParameter; /* script a, 5th value; given to each bobbing actor (move 7) */
    u8 unknown502[2];
    s8 paletteTimer;     /* 0x504: Sabata_UpdatePalette */
    u8 unknown505;
    u8 paletteMode, paletteShift;
    u32 paletteBank;     /* 0x508 */
    u8 unknown50C[4];
    u8 shakeAngle;       /* 0x510: Sabata_UpdateFrame offsets the sprite while flag 0x20000 */
    u8 shakeStrength;
    u8 unknown512;
    u8 trembleFrames;    /* 0x513: random offsets, counted down */
    u8 unknown514[0xA];
    u8 emitBursts;       /* 0x51E: sparks while a cutscene instance */
    u8 cameraShakeFrames;
    struct ConvergingEffectState convergingParticles; /* 0x520 */
    struct ContactPosition chargePoint; /* 0x5F8: where the converging particles meet */
    /* 0x600: copies made by Sabata_InitFromScript */
    u16 normalPalette[256];
    u16 hitPalette[256];
    u16 lightHitPalette[256];
    u16 blendPalette[16]; /* 0xC00: Sabata_UpdatePalette writes the blend here */
    struct ContactPosition movementTarget; /* 0xC20 */
    u8 unknownC28[8];
    struct CameraTracking camera;  /* 0xC30 */
    u32 stageScripts[2];           /* 0xC60: script e; run once when a stage ends */
};

typedef char SabataSizeCheck[sizeof(struct Sabata) == 0xC68 ? 1 : -1];

static inline void Sabata_SetFlags(struct Sabata *sabata, u32 flags)
{
    sabata->base.actionFlags |= flags;
}

/* Ask for a move; Sabata_StartRequestedMove starts it next frame. */
static inline void Sabata_RequestMove(struct Sabata *sabata, u32 move)
{
    sabata->base.actionAnimation = move;
}

/* Start controller step STEP of MODE (index is always 0). */
static inline void Sabata_StartStep(struct Sabata *sabata, u32 mode, u32 index, u32 step)
{
    sabata->base.actionMode = mode;
    sabata->base.actionIndex = index;
    sabata->base.actionPhase = step;
    sabata->base.actionTimer = 0;
    sabata->base.actionEnter = 1;
}

/* Install MOVE's update directly (a hit reaction does this instead of requesting it). */
static inline void Sabata_EnterMove(struct Sabata *sabata, void *update, u8 move)
{
    sabata->base.actionState = move;
    sabata->base.actionCallback = update;
    sabata->base.callbackFrame = 0;
    sabata->base.actionChanged = 1;
    sabata->base.reactionPhase = 0;
    sabata->base.reactionTimer = 0;
}

/* First frame of a step: clears the entry flag and the move's finished flag. */
static inline u8 Sabata_TakeStepEntry(struct Sabata *sabata)
{
    if (sabata->base.actionEnter) {
        sabata->base.actionEnter = 0;
        sabata->base.actionFinished = 0;
        return 1;
    }
    return 0;
}

/* The step ran to its end: Sabata_SelectStep picks the next one. */
static inline void Sabata_FinishStep(struct Sabata *sabata)
{
    sabata->lastStep = sabata->base.actionPhase;
    sabata->stepDone = 1;
    sabata->stepOutcome = SABATA_OUTCOME_FINISHED;
}

/* A move's phase within the move (base reactionPhase), with a fresh frame count. */
static inline void Sabata_EnterMovePhase(struct Sabata *sabata, u8 phase)
{
    sabata->base.reactionPhase = phase;
    sabata->base.reactionTimer = 0;
}

void Sabata_EndStep(struct Sabata *, s32 outcome);
void Sabata_FireProjectile(struct Sabata *);
void SabataMove_Dazed(struct Sabata *);
void SabataMove_Shoot(struct Sabata *);
void SabataMove_Spin(struct Sabata *, s32);
void SabataMove_Stagger(struct Sabata *);
void SabataMove_Knockback(struct Sabata *, s32);
#endif

#ifndef GUARD_SPIDER_H
#define GUARD_SPIDER_H

#include "monsters/chase_actor.h"
#include "effects/shadows/scaled_shadow_types.h"

/* Spider.flags. */
enum SpiderFlags {
    SPIDER_HIDDEN = 1,          /* waiting above the floor to drop (script keyword 'f') */
    SPIDER_PURSUING_PLAYER = 2, /* sent after the player by scene command 6 (Spider_BeginPlayerPursuit) */
    SPIDER_TETHER_PENDING = 4,  /* routing to the coffin (Spider_TryRouteToCoffin) */
    SPIDER_SLOWED = 8,          /* slowed by world flag 0x20 (Spider_UpdateLightSlowdown) */
    SPIDER_SLOWDOWN_ENABLED = 16, /* script keyword 'T': world flag 0x20 slows this spider */
};

/* Index into the Spider's state-0 behavior table (sSpiderActionHandlers), as Chase_SetBehavior
 * and the SetState helpers take it. 0 to 3 are the shared route steps; 4, 8 and 14 are empty. */
enum SpiderBehavior {
    SPIDER_BEHAVIOR_IDLE = 5,          /* Spider_UpdateIdleWander: stand, then wander or pause */
    SPIDER_BEHAVIOR_NAVIGATE_TURN = 6, /* Spider_WaitForNavigateTurn */
    SPIDER_BEHAVIOR_NAVIGATE = 7,      /* Spider_UpdateProbeNavigation: walk to the route goal */
    SPIDER_BEHAVIOR_RETREAT = 12,      /* Spider_UpdateRetreat: run to a waypoint away from the target */
    SPIDER_BEHAVIOR_RETREAT_TURN = 13, /* Spider_WaitForRetreatTurn */
    SPIDER_BEHAVIOR_PAUSE = 15,        /* Spider_TickActionUntilComplete while Spider_Pause runs */
    SPIDER_BEHAVIOR_SHOOT = 16,        /* Spider_WaitForShot while Spider_UpdateShotWindup runs */
};

/* Directional animation slots of the Spider profile (SceneActorAnimation_SelectDirectionalEntry). */
enum SpiderAnimation {
    SPIDER_ANIM_IDLE = 0,
    SPIDER_ANIM_WALK = 1,
    SPIDER_ANIM_HURT = 3,  /* hit knockback and defeat */
    SPIDER_ANIM_SHOOT = 5, /* the shot windup; the shot leaves on sequence frame 3 */
    SPIDER_ANIM_PAUSE = 14, /* the pause before it moves again (low confidence) */
};

/* Control kinds the Spider installs with SceneActorChase_SetControl. */
enum SpiderControlKind {
    SPIDER_CONTROL_STANDING = 0,
    SPIDER_CONTROL_WALK = 1,
    SPIDER_CONTROL_TURN = 2,
    SPIDER_CONTROL_SHOT_WINDUP = 3,
    SPIDER_CONTROL_DELAYED_RESTORE = 14, /* SceneActorReaction_RestoreAlternateAfterDelay */
    SPIDER_CONTROL_DEFEATED = 16,
    SPIDER_CONTROL_HIT = 18,
    SPIDER_CONTROL_RETREAT_GATE = 26, /* group.common.gate.control, Spider_WaitForRetreatGate */
    SPIDER_CONTROL_PAUSE = 0x22,
    SPIDER_CONTROL_DROP = 0x23,
};

/* The block at RoomActor.shadow (0x320): a terrain shadow and, at 0x360, the scaled shadow the
 * hidden spider casts while it hangs above the floor. */
struct SpiderShadows {
    struct TerrainShadow terrain;
    struct ScaledShadow scaled;
};

/* Spider's class fields past the chase actor (Spider_Create allocates 0x65C bytes). */
struct Spider {
    struct ChaseActor chase;
    struct SceneActorChaseTarget *shotTarget; /* the target when the shot windup began */
    s16 wanderTimer;                          /* frames until the next wander goal (60 or 120) */
    s16 pauseFrames;                          /* length of Spider_Pause: 60 + random 0..127 */
    u16 flags;                                /* enum SpiderFlags */
    u16 coffinTimer;                          /* counts down from 300 while the coffin is left alone */
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
};

#endif // GUARD_SPIDER_H

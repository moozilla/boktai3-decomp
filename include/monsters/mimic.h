#ifndef GUARD_MIMIC_H

#define GUARD_MIMIC_H

#include "effects/particles/spark_particle_spawn.h"
#include "player/target_registry/target_registration.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"

#include "scene/actor/scene_actor_attachment.h"

#include "scene/motion/scene_actor_availability.h"

#include "scene/actor/scene_actor_control_phase.h"

#include "scene/collision/scene_actor_restoration.h"

#include "scene/actor/scene_actor_placement.h"

#include "ui/title/actor_animation_controller.h"

#include "scene/actor/scene_actor_init_dispatch.h"

#include "monsters/scene_actor_init_group.h"

#include "monsters/scene_actor_init_graphics.h"

#include "monsters/scene_actor_init_body.h"

#include "scene/collision/scene_body_api.h"

#include "engine/video/display_sequence_inline.h"

#include "scene/actor/scene_actor_control_motion.h"

#include "scene/motion/scene_actor_displacement.h"

#include "player/player.h"

#include "script/script_utility.h"
#include "monsters/chase_actor.h"

/* Mimic.flags. */
enum MimicFlag {
    /* Leaping back to the home position (Mimic_RouteHome) instead of at the target; set by a
     * give-up and by Mimic_ReturnAfterHit, cleared on waking and when it lands on its home cell
     * (Mimic_Land), where it closes again. */
    MIMIC_FLAG_RETURN_HOME = 0x1,
};

/* State 0, phase 0 (RoomActor.actionCallbacks = sMimicActionHandlers). Entries 1, 3, 5-7, 9
 * and 10 are the shared route steps (the same slots as the Dog's); 4 and 11-14 are empty. */
enum MimicAction {
    MIMIC_ACTION_WAIT_CLOSED = 0,       /* Mimic_WaitClosed */
    MIMIC_ACTION_OPEN = 2,              /* Mimic_Open */
    MIMIC_ACTION_RETURN_AFTER_HIT = 8,  /* Mimic_ReturnAfterHit */
    MIMIC_ACTION_LEAP = 15,             /* Mimic_Leap */
    MIMIC_ACTION_LAND = 16,             /* Mimic_Land */
    MIMIC_ACTION_GIVE_UP = 17,          /* Mimic_GiveUpChase */
};

/* The kind argument of SceneActorChase_SetControl for the Mimic's controls. */
enum MimicControlKind {
    MIMIC_CONTROL_CLOSED = 0,    /* onStanding, Mimic_PlayClosed */
    MIMIC_CONTROL_OPEN = 1,      /* onAlternateEntry, Mimic_PlayOpen */
    MIMIC_CONTROL_LEAP = 0x23,   /* Mimic_PlayLeap */
    MIMIC_CONTROL_LAND = 0x24,   /* Mimic_PlayLanding */
    MIMIC_CONTROL_GIVE_UP = 0x25, /* Mimic_PlayGiveUp */
    MIMIC_CONTROL_DROP = 0x26,   /* Mimic_PlayDrop (keyword 'f') */
};

/* Animation profile slots (SceneActorAnimation_SelectEntryFlags). 15 and 16 are low
 * confidence: 16 opens the chest and ends a landing next to a target, 15 ends one without. */
enum MimicAnimationSlot {
    MIMIC_ANIMATION_CLOSED = 0,
    MIMIC_ANIMATION_HIT = 3,
    MIMIC_ANIMATION_DEFEAT = 10,
    MIMIC_ANIMATION_LEAP = 14,
    MIMIC_ANIMATION_LAND_SHUT = 15,
    MIMIC_ANIMATION_OPEN = 16,
};

/* The Mimic (MONSTER_CATEGORY_MIMIC): a treasure chest that wakes once a hit takes its health
 * below half, or when a player presses A next to it, then leaps after the target and leaps
 * home when it gives up (docs/subsystems/monsters.md, "Mimic"). A ChaseActor plus a route
 * probe; 0x664 bytes (Mimic_Create). */
struct Mimic {
    struct ChaseActor chase;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination; /* the route probe's goal buffer */
    struct ContactPosition origin;      /* home: the keyword 'p' position */
    u16 originCell;                     /* home terrain cell */
    u16 timer;                          /* only zeroed (Mimic_OnRouteReset); low confidence */
    u16 flags;                          /* enum MimicFlag */
    u8 leapSpeed;                       /* keyword 's' (default 10): leap speed is 2 less to 1 more */
    u8 unknown65F;
    s32 wakeHealth;                     /* half the starting health: a hit below it wakes the chest */
};

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

void Mimic_GiveUpWhenGateExpires(struct ChaseActor *actor);
u32 Mimic_GetFlipForDirection(s32 direction);
s32 Div(s32, s32);
s32 Mod(s32, s32);
u8 *TerrainModifiers_FindCellOverride(s32, s32);
u8 Mimic_RouteToTarget(struct ChaseActor *actor);
u8 Mimic_RouteHome(struct Mimic *mimic);
extern s16 gSineTable[];
u8 Mimic_IsTargetGone(struct ChaseActor *actor);
s32 ActorAttachment_IsUnavailable(void *);
u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);
void *Bestiary_GetEntryForActor(u32, u32);
void Bestiary_UnlockEntry(void *);
u8 SceneActorTarget_TrySelectNearestParticipant(struct ChaseActor *);
void Mimic_AbandonTarget(struct ChaseActor *actor);
void SceneActorReaction_HandleColliderContact(void *, s32, void *);
void Mimic_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *ctx);
void Mimic_OnBodyContact(void *a, s32 b, void *actor);
void SceneActorCollision_InitAttack(void *, void *, void *, void (*)(void), u32, void *);
void SceneActorCollision_InitBody(void *, void *, void *, void (*)(void), void *);
void *SceneActorContacts_FindObjectById(u16);
u8 Mimic_FindPlayerOpening(struct ChaseActor *p);
void Mimic_StartChase(struct ChaseActor *obj);
void SceneActorControl_DispatchControl(void *);
s32 Mimic_PostUpdate(struct ChaseActor *actor);
void SceneActor_UpdateBehaviorCallbacks(struct ChaseActor *);
void SceneActorEffects_ReleaseResources(struct ChaseActor *);
void Mimic_InitProfile(struct ChaseActor *actor);
void Mimic_InitColliders(void *p);
s32 Mimic_OnUpdate(struct ChaseActor *actor);
void Mimic_PlayOpen(struct ChaseActor *p);
void Mimic_PlayClosed(struct ChaseActor *p);
void Mimic_RecoverFromHit(struct ChaseActor *actor);
void Mimic_UpdateDefeat(struct ChaseActor *actor, s32 frame);
s32 Mimic_LookForPlayer(struct ChaseActor *actor);
u8 Mimic_OnHit(struct ChaseActor *actor);
s32 Mimic_OnBehaviorComplete(void);
void Mimic_OnRouteReset(struct ChaseActor *actor);
void Mimic_OnNotice(struct ChaseActor *actor);
void Mimic_PlayDrop(struct ChaseActor *p);
void Mimic_InstallActionTable(struct ChaseActor *actor);
void Mimic_InstallAlertTable(struct ChaseActor *actor);
s32 Mimic_Update(struct ChaseActor *actor);
s32 Mimic_Destroy(struct ChaseActor *actor);
void SceneActorReaction_OnEnemyDefault(void);
u8 SceneActorTarget_UpdateTrackedContact(void *);
void SceneActorTarget_ResolvePendingObject(void);
void SceneActorReaction_ResolvePlacementDamage(void);
void SceneActorPlacement_ResetStateThree(void);
void SceneActorReaction_BeginTargetRecovery(void);
void SceneActorScript_OnCommand(void *actor, const u16 *command);
void SceneActorMovement_ResolveRoutePosition(void *);
void SceneActorBehavior_InitializeShadow(void *);
u32 Route_GetCurrentPointFacing(void *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorBehavior_InstallCallbackTables(void *);
void SceneActorTerrain_ReadScriptParameters(void *);
void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);
u8 SceneActorRegistry_LinkActor(void *);
s32 Mimic_Init(void *object);
void Mimic_ReturnAfterHit(struct ChaseActor *actor);
void Mimic_PlayLeap(struct ChaseActor *actor);
void Mimic_PlayLanding(struct ChaseActor *p);
void Mimic_PlayGiveUp(struct ChaseActor *p, s32 frame);
void Mimic_UpdateIdleState(void);
void Mimic_WakeOnAlert(struct ChaseActor *actor);
void Mimic_Create(void);
#endif

#ifndef GUARD_MIMIC_H

#define GUARD_MIMIC_H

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

/* Complete 0x664 allocation, with the common actor prefix kept flat. */

struct Mimic {
    struct ChaseActor chase;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
    struct ContactPosition origin;
    u16 originCell, timer;
    u16 reactionFlags;
    u8 leapSpeed, unknown65F;
    s32 healthThreshold;
};

static inline void MimicChase_ClearBits(u16 *field, u32 bits)
{
    *field &= ~bits;
}

s32 Nav_IsPositionInMesh(void *, struct ContactPosition *, struct ContactPosition *);

s32 Terrain_ApplyBlocked(void *, struct ContactPosition *, struct ContactPosition *);

void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
extern void *gMimicActionHandlers[];
void Mimic_ResetExpiredTarget(struct ChaseActor *actor);
u32 SceneActor_GetDirectionFlags(s32 direction);
s32 Div(s32, s32);
s32 Mod(s32, s32);
u8 *TerrainModifiers_FindCellOverride(s32, s32);
u8 Mimic_TryTargetRoute(struct ChaseActor *actor);
u8 Mimic_TryPursuitRoute(struct Mimic *mimic);
extern const s16 gUnk_086149C4[];
u8 SceneActor_IsCollisionTargetUnavailable(struct ChaseActor *actor);
s32 ActorAttachment_IsUnavailable(void *);
u8 Sprite_BlinkUntilExpired(void *, s32, s32, s32);
void SparkParticle_Spawn(void *, u32, void *, s32, s32, s32, s32, s32);
void *Bestiary_GetEntryForActor(u32, u32);
void Bestiary_UnlockEntry(void *);
u8 SceneActorTarget_TrySelectNearestParticipant(struct ChaseActor *);
void SceneActor_ResetCollisionReaction(struct ChaseActor *actor);
void SceneActorReaction_HandleColliderContact(void *, s32, void *);
void Mimic_OnAttackContact(u8 *unused, struct ContactCollider *obj, struct ChaseActor *ctx);
void Mimic_OnBodyContact(void *a, s32 b, void *actor);
void SceneActorCollision_InitAttack(void *, void *, void *, void (*)(void), u32, void *);
void SceneActorCollision_InitBody(void *, void *, void *, void (*)(void), void *);
void SceneActorBehavior_CallActionScript(u8 *);
void *SceneActorContacts_FindObjectById(u16);
u8 SceneActor_FindNearbyActivePlayer(struct ChaseActor *p);
void Mimic_BeginTargetResponse(struct ChaseActor *obj);
extern const u8 gMimicAltBehaviorHandlers[];
void SceneActorControl_DispatchControl(void *);
s32 Mimic_UpdateReactionState(struct ChaseActor *actor);
void SceneActor_UpdateBehaviorCallbacks(struct ChaseActor *);
void SceneActorEffects_ReleaseResources(struct ChaseActor *);
void Mimic_InitProfile(struct ChaseActor *actor);
void SceneActor_InitializeReactionColliders(void *p);
s32 Mimic_UpdateBehavior(struct ChaseActor *actor);
void SceneActor_EnterFlaggedEntryPhase(struct ChaseActor *p);
void Mimic_OnAnimationStateChanged(struct ChaseActor *p);
void Mimic_ConvergeAndTurn(struct ChaseActor *actor);
void Mimic_UpdateDefeatBlink(struct ChaseActor *actor, s32 frame);
s32 SceneActor_AcquireCollisionTarget(struct ChaseActor *actor);
u8 Mimic_StartHitReaction(struct ChaseActor *actor);
s32 Mimic_OnBehaviorComplete(void);
void Mimic_ResetPursuitDrawable(struct ChaseActor *actor);
void SceneActor_PrepareStationaryReaction(struct ChaseActor *actor);
void SceneActor_RestoreSavedTargetOnCompletion(struct ChaseActor *p);
void Mimic_InitBehaviorTable(struct ChaseActor *actor);
void Mimic_InitActionTable(struct ChaseActor *actor);
s32 Mimic_OnUpdate(struct ChaseActor *actor);
s32 Mimic_ReleaseResources(struct ChaseActor *actor);
void SceneActorReaction_OnEnemyDefault(void);
u8 SceneActorTarget_UpdateTrackedContact(void *);
void SceneActorTarget_ResolvePendingObject(void);
void SceneActorReaction_ResolvePlacementDamage(void);
void SceneActorPlacement_ResetStateThree(void);
void SceneActorReaction_BeginTargetRecovery(void);
void SceneActorScript_OnCommand(void *actor, const u16 *command);
void SceneActorReaction_SetMotionMode(void);
void SceneActorMovement_ResolveRoutePosition(void *);
void SceneActorBehavior_InitializeShadow(void *);
u32 Route_GetCurrentPointFacing(void *);
s32 TargetRegistry_RegisterActor(void *, void *, void *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorBehavior_InstallCallbackTables(void *);
void SceneActorTerrain_ReadScriptParameters(void *);
void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);
u8 SceneActorRegistry_LinkActor(void *);
s32 Mimic_Init(void *object);
void Mimic_UpdateHitRecovery(struct ChaseActor *actor);
void SceneActor_LeapTowardTarget(struct ChaseActor *actor);
void SceneActor_EnterShadowlessPhase(struct ChaseActor *p);
void SceneActor_WaitForCategoryAttachment(struct ChaseActor *p, s32 frame);
void Mimic_UpdateIdleState(void);
void Mimic_BeginActionResponse(struct ChaseActor *actor);
void Mimic_Create(void);
#endif

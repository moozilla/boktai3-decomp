#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/motion/scene_actor_availability.h"
#include "monsters/skeleton/skeleton.h"
#include "scene/motion/scene_actor_gate.h"
#include "monsters/golem/golem.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_turn.h"
#include "engine/word_flags.h"
#include "engine/engine_pause.h"
#include "scene/terrain/terrain_collision.h"

/* Resolve contact flags, animation, and pursuit routing. The normal chase
 * continuation returns zero even after installing its control. */

u8 Skeleton_ReactToContact(struct Skeleton *actor)
{
    struct Skeleton *body = actor->chase.base.context;
    struct SceneActorChaseGroup *group = &actor->chase.group;

    if (!(actor->chase.base.hitAttributes & 0x20000)) {
        if (actor->chase.base.reactionSoundVariant == 0)
            Sound_PlaySong(0x211);
        else
            Sound_PlaySong(0x13E);
    }
    SceneActorScript_TriggerCallOnCount((struct ChaseActor *)actor);
    if (SceneActorChase_QueryMotionFlags(&actor->chase, 0x2000)) {
        actor->chase.base.body.direction = actor->chase.base.reactionDirection + 0x80;
        SceneActorAnimation_SelectDirectionalEntry(&actor->chase.base, SKELETON_PROFILE_IDLE);
        SceneActorChase_ClearMotionFlags(&actor->chase, 0x2020);
        SceneActorChase_SetActorFlags(actor, 0x10);
        group->destination->pad = 0;
        SceneActorChase_TrackPlayer(&actor->chase);
        if (!SceneActorChase_Arrive(actor)) {
            if (!SceneActorChase_TryRoute(&actor->chase, group->route,
                                          &actor->chase.base.body.position,
                                          &actor->chase.base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, actor->chase.base.onAlternateEntry, 1);
        SceneActorChase_SetBehavior(actor, 7);
        actor->chase.base.animationDurationScale = Div(0x40, 3);
        return 1;
    }
    if (SceneActorChase_QueryMotionFlags(&actor->chase, 0x8002)) {
        SceneActorChase_ClearMotionFlags(&actor->chase, 0x20);
        return 0;
    }
    if (actor->chase.base.hitReactionFlags & 0xC0000) {
        SceneActorChase_SetControl(actor, actor->chase.base.onReaction, 0x12);
        SceneActorChase_SetState(actor, 3, 0, 0);
        SceneActorChase_ClearWordFlags(&actor->chase.base.statusFlags, 0x1000000);
        return 1;
    }
    SceneActorChase_ClearMotionFlags(&actor->chase, 0x20);
    if (SceneActorChase_QueryMotionFlags(&actor->chase, 0x100))
        return 0;
    if (actor->chase.base.hitLockTimer)
        return 0;
    if (SceneActorChase_TrackingFlags(&actor->chase.base.tracking, 0x10))
        return 0;
    if (SceneActorChase_QueryMotionFlags(&actor->chase, SCENE_ACTOR_MOTION_GATE_CONTROL)) {
        if (SceneActorChase_BeginContactAnimation(&actor->chase))
            Sound_PlaySong(0x3A7);
        if (!actor->chase.base.tracking.target)
            return 0;
        SceneActorChase_SetActorFlags(actor, 0x80);
        SceneActorChase_GroupSetFlags(group, SCENE_ACTOR_GATE_PENDING);
        SceneActorChase_TrackPlayer(&actor->chase);
        if (!SceneActorChase_Arrive(actor)) {
            body->contactAttackCooldown = 0;
            if (!SceneActorChase_TryRoute(&actor->chase, group->route,
                                          &actor->chase.base.body.position,
                                          &actor->chase.base.tracking.target->position)) {
                Callback_InvokeActor(actor, group->fallback);
                return 0;
            }
        }
        SceneActorChase_SetControl(actor, group->common.gate.control, 0x1A);
        SceneActorChase_SetBehavior(actor, 12);
        actor->chase.base.animationDurationScale = 0x20;
        return 1;
    }
    if (SceneActorChase_BeginContactAnimation(&actor->chase))
        Sound_PlaySong(0x3A7);
    if (!actor->chase.base.tracking.target)
        return 0;
    SceneActorChase_TrackPlayer(&actor->chase);
    SceneActorChase_SetActorFlags(actor, 0x10);
    group->destination->pad = 0;
    if (!SceneActorChase_Arrive(actor)) {
        body->contactAttackCooldown = 0;
        if (!SceneActorChase_TryRoute(&actor->chase, group->route, &actor->chase.base.body.position,
                                      &actor->chase.base.tracking.target->position)) {
            Callback_InvokeActor(actor, group->fallback);
            return 0;
        }
    }
    SceneActorChase_SetControl(actor, actor->chase.base.onAlternateEntry, 1);
    SceneActorChase_SetBehavior(actor, 7);
    actor->chase.base.animationDurationScale = 0x20;
    return 0;
}

/* Skeleton_UpdateProbeApproach: control phase that moves the actor toward its nav probe descriptor (+0x5D0): turns on a probe event, otherwise accelerates; changes state on arrival */

void Skeleton_UpdateProbeApproach(struct Skeleton *actor)
{
    struct SceneActorChaseGroup *nav = &actor->chase.group;
    struct Skeleton *control = actor->chase.base.context;
    s32 speed;

    if (SceneActorControl_TakeFlag(&actor->chase.base.stateEntered)) {
        SceneActorChase_SetControl(actor, Skeleton_UpdateTargetTransition, 0x3B);
        {
            u32 bit = 0x200;
            control->actionFlags |= bit;
        }
    }
    if (SceneActorReaction_IsRangeReady(&actor->chase)) {
        if ((u8)Callback_InvokeActor(actor, actor->chase.base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(&actor->chase))
            return;
    }
    speed = Callback_InvokeActor(actor, actor->chase.base.animationQuery.opaque);
    actor->chase.base.animationDurationScale = 0x20;
    SceneActorTurn_ApplyActorDuration(&actor->chase);
    if (NavMesh_ConsumeProbeEvent(nav->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, nav->route, 0x20, 0x20, speed)) {
            Skeleton_ReturnToBehavior(&actor->chase, 16);
            SceneActorChase_SetControl(actor, actor->chase.base.onStanding, 0);
            return;
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, nav->route, 0x20, 0x20,
                                                             speed)) {
        Skeleton_SetState(&actor->chase, 3, 1, 0);
        {
            u32 bit = 0x100;
            control->actionFlags |= bit;
        }
        return;
    }
    actor->chase.base.stateTimer++;
}

void Skeleton_UpdateEntryPhase(struct Skeleton *actor)
{
    if (SceneActorControl_TakeFlag(&actor->chase.base.stateEntered))
        SceneActorChase_SetControl(actor, actor->chase.base.onEntry, 2);
    if (SceneActorReaction_IsRangeReady(&actor->chase)) {
        if ((u8)Callback_InvokeActor(actor, actor->chase.base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(&actor->chase))
            return;
    }
    if (actor->chase.base.stepDone) {
        Skeleton_ReturnToBehavior(&actor->chase, 15);
        SceneActorChase_SetControl(actor, actor->chase.base.onStanding, 0);
    } else
        ++actor->chase.base.stateTimer;
}

void Skeleton_UpdateEntryRecoveryPhase(struct Skeleton *actor)
{
    if (SceneActorControl_TakeFlag(&actor->chase.base.stateEntered))
        SceneActorChase_SetControl(actor, actor->chase.base.onEntry, 2);
    if (SceneActorReaction_IsRangeReady(&actor->chase)) {
        if ((u8)Callback_InvokeActor(actor, actor->chase.base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(&actor->chase))
            return;
    }
    if (actor->chase.base.stepDone) {
        SceneActorTerrain_EnterState(&actor->chase, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorApproach_UpdateRange, 60);
    } else
        ++actor->chase.base.stateTimer;
}
void SceneActorRoute_UpdateWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateTriggeredWaitPhase(struct ChaseActor *);
void SceneActorRoute_UpdateAdvancePhase(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void SceneActorRoute_UpdateContactRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *);
void SceneActorControl_UpdateRouteApproach(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
void SceneActorReaction_UpdateContactRoute(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *);
void SceneActorReaction_UpdateRouteReturn(struct ChaseActor *);
static void *sSkeletonActionHandlers[] = {
    SceneActorRoute_UpdateWaitPhase,
    SceneActorRoute_UpdateTriggeredWaitPhase,
    SceneActorRoute_UpdateAdvancePhase,
    SceneActorRoute_UpdateTimedPhase,
    NULL,
    SceneActorRoute_UpdateContactRecovery,
    SceneActorRoute_UpdateReturnEntry,
    SceneActorRoute_UpdateRouteCompletion,
    SceneActorControl_UpdateRouteApproach,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
    SceneActorReaction_UpdateContactRoute,
    SceneActorControl_UpdateEntryTransition,
    SceneActorReaction_UpdateRouteReturn,
    Skeleton_UpdateProbeApproach,
    Skeleton_UpdateEntryPhase,
    Skeleton_UpdateEntryRecoveryPhase,
};

void Skeleton_SetMovementControlPreset(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sSkeletonActionHandlers;
}

s32 Skeleton_Update(struct Skeleton *actor)
{
    u32 motionMask;
    SceneActorReaction_TickHiddenResponse(&actor->chase);
    motionMask = 0x2000;
    if ((actor->chase.base.motionFlags & motionMask) || actor->chase.base.hitLockTimer == 0) {
        Callback_InvokeActor(actor, actor->chase.base.stateCallbacks[actor->chase.base.state]);
        SceneActorControl_DispatchControl(actor);
    }
    Skeleton_UpdateActionFlags(actor);
    return 1;
}

static inline u8 sameRegion(u16 *region)
{
    if (gGameState->region == *region)
        return 1;
    return 0;
}

static inline u32 test(u32 mask, u32 flags)
{
    return mask & flags;
}

static inline void dispatch(void **callback, void *context)
{
    Callback_InvokeActor(context, *callback);
}

static inline u8 pending(struct Skeleton *actor)
{
    u32 mask = 0x10;
    if (actor->actionFlags & mask)
        return 1;
    return 0;
}

s32 Skeleton_UpdateBehaviorCallbacks(struct ChaseActor *actor)
{
    struct Skeleton *state = (void *)actor;
    struct SceneActorRegistryControlGroup *block = &state->chase.group.common;
    if (Engine_PauseBits(0x400))
        return 0;
    if (Flags_MaskedWord(4, gPlayerSlotStatus))
        return 0;
    if (!test(2, actor->base.behaviorFlags)) {
        if (!sameRegion(&actor->base.regionId)) {
            SceneActorPlacement_HideActor(actor, 0);
            return 0;
        }
        if (!SceneActor_ActionsBlocked(actor) && !pending(state)) {
            if (!(u8)Callback_InvokeActor(actor, actor->base.onDamage))
                Callback_InvokeActor(actor, block->fallback);
        }
        SceneActorBehavior_DispatchPendingFlags(actor);
        SceneActor_UpdateStatus(actor);
        dispatch(&actor->base.onUpdate, actor->base.context);
        SceneActorBehavior_UpdateTimersAndContacts(actor);
        SceneActorMotion_Update(actor);
        SceneActorPlacement_ConsumeShakeFlags(actor);
        SceneActorTarget_OnBindingChanged(actor);
        return 1;
    }
    if (!(actor->base.behaviorFlags & 1) && sameRegion(&actor->base.regionId))
        SceneActorPlacement_ShowActor(actor, 0);
    SceneActorTarget_OnBindingChanged(actor);
    return 0;
}

u32 Skeleton_Destroy(struct Skeleton *actor)
{
    Collider_Remove(&actor->bodyCollider);
    SceneActorEffects_ReleaseResources(actor);
    return 0;
}

static inline u8 SkeletonInit_TestSkeletonFlags(struct Skeleton *actor, u32 mask)
{
    if (actor->actionFlags & mask)
        return 1;
    return 0;
}

static inline void SkeletonInit_ResetFlags(void *object)
{
    struct Skeleton *actor = object;
    actor->actionFlags = 0;
}

static inline void SkeletonInit_SetFlags(struct Skeleton *actor, u32 mask)
{
    actor->actionFlags |= mask;
}

static inline void SkeletonInit_ReadWidgetRelativePalette(struct DisplayKeyframeState *widget)
{
    widget->paletteIndex = Script_GetPc() ? Script_GetValue() + 0x12B : 0x12B;
}
void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
void Skeleton_ReviveFromScript(struct ChaseActor *);
void Skeleton_BeginStationaryPursuit(struct ChaseActor *);
void Skeleton_HandleVisibilityRequest(struct ChaseActor *, const u16 *);
static void (*sSkeletonScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Skeleton_ReviveFromScript,
    Skeleton_BeginStationaryPursuit,
    Skeleton_HandleVisibilityRequest,
};

static inline void SkeletonInit_InstallContactDefaults(struct ChaseActor *instance)
{
    instance->base.onContact = Skeleton_ReactToContact;
    MonsterInit_WriteDataPointer(&instance->base.commandTable.opaque, sSkeletonScriptCommands);
    instance->base.sinkCallback = SceneActorReaction_SinkThenDefeat;
}

static inline void SkeletonInit_EnableInitialFlags(struct ChaseActor *instance)
{
    MonsterInit_SetTargetingFlags(&instance->base.tracking, 1);
    MonsterInit_SetBehaviorFlags(instance, 0x1600000);
    MonsterInit_SetStatusFlags(instance, 0x8000008);
    MonsterInit_SetMotionFlags(instance, SCENE_ACTOR_MOTION_GATE_CONTROL);
}

static inline void SkeletonInit_InstallCompletionCallbacks(struct ChaseActor *instance)
{
    instance->base.onMessage = SceneActorScript_OnCommand;
    instance->base.update = (SceneActorResultCallback)Skeleton_UpdateBehaviorCallbacks;
    instance->base.destroy = (SceneActorResultCallback)Skeleton_Destroy;
}

s32 Skeleton_Init(void *object)
{
    struct Skeleton *instance = object;
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &instance->chase.group;
    struct SceneActorBody *body = &instance->chase.base.body;
    /* concession-ok(const-local): the ROM writes 0 to one stack word (sp+0x10) and passes it as the fixed CpuSet source for both 8-byte position clears; per-call CpuFill32 temporaries get separate slots, so the original declared this single fill word. */
    u32 zero;
    struct ContactPosition origin;
    u32 flag;

    SkeletonInit_ResetFlags(instance);
    SceneActorRegistry_SetObjectContext(actor, actor, 1, 1);
    MonsterInit_SetCategory(actor, Script_GetKeywordValue(0x6B, MONSTER_CATEGORY_SKELETON));
    if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_SKELETON_ARMED)
        WordFlags_Set(SKELETON_ACTION_RESTORE_ARMED, &instance->actionFlags);
    SceneActor_UpdateProfileForCategory(actor);

    if (MonsterInit_GetDrawableKind(actor) == 0) {
        struct SceneActorAnimationSequenceDrawable *drawable;
        actor->base.drawable = Heap_Alloc(sizeof(*drawable));
        Memory_Clear(actor->base.drawable, sizeof(*drawable));
        drawable = (void *)(actor->base.drawable);
        MonsterInit_InitializeSprite((u8 *)drawable, 0xAE52, 0);
        if (actor->base.category == 0x11 || MonsterInit_GetCategory(actor) == 0x17)
            drawable->sprite.priority = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(sizeof(struct SceneActorAnimationTileDrawable));
        Memory_Clear(actor->base.drawable, sizeof(struct SceneActorAnimationTileDrawable));
        heap = actor->base.drawable;
        MonsterInit_ClearPosition(&zero, &origin);
        MonsterInit_InitializeWidget(heap, 0xCB05, 0xAE52, &origin);
        actor->base.animationIndex = 0xFF;
    }

    MonsterInit_InitializePursuitBody(instance, &zero);
    Skeleton_ReadDefeatOptions(actor);
    Skeleton_ReadAttackCooldowns(actor);
    SceneActorScript_ReadCallScriptConfig(actor);

    MonsterInit_ReadPalette(actor, 0x13C, 0x146);
    SceneActorControl_InitBehaviorColliders(actor);

    MonsterInit_InstallSequenceCallbacks(
        actor, Skeleton_Update, SceneActorReaction_SelectTileParameter,
        Skeleton_TurnTowardRouteFacing, Skeleton_UpdateInactiveState, Skeleton_UpdateIdleState,
        Skeleton_UpdateReactionTransition, Skeleton_ConvergeDisplacedPosition,
        Skeleton_UpdateDefeat, SceneActorReaction_OnEnemyDefault,
        SceneActorTarget_UpdateTrackedContact, SceneActorTarget_ResolvePendingObjectSkeleton,
        SceneActorReaction_ResolvePlacementDamage, SceneActorPlacement_ResetStateThree);
    MonsterInit_InitializeGroupWithBounds(
        group, &instance->routeProbe, &instance->destination, Skeleton_UpdateDownedState,
        SceneActorReaction_ReturnToRouteEntry, SceneActorReaction_BeginTargetRecovery, 0, 1, body);
    SceneActorMovement_ResolveRoutePosition(instance);
    MonsterInit_SetRouteReset(actor, Skeleton_ResetRouteReaction);
    group->responseCallback = 0;
    MonsterInit_SetReactionGate(actor, SceneActorReaction_UpdateGate);
    group->routeRestoreCallback = Skeleton_RestorePursuitRoute;
    SkeletonInit_InstallContactDefaults(actor);
    actor->base.bounceTenths = 0;
    instance->healthThreshold = (s16)MonsterInit_GetHealth(actor) >> 1;
    SkeletonInit_EnableInitialFlags(actor);
    MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~1);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    MonsterInit_ReadInitialMode(actor);
    flag = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        flag = 1;
    }

    if (flag != 1) {
        MonsterInit_SetState(actor, 0, 0, 0);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }

    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue(0x53, 0) != 0 || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);

    SceneActorAnimation_SelectDirectionalEntry(&actor->base, SKELETON_PROFILE_IDLE);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile,
                  actor->base.drawable);

    MonsterInit_InitializeReceiver(actor);
    Skeleton_InitVariantMotion(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Skeleton_SetMovementControlPreset(actor);
    Skeleton_SetAttackControlTable(actor);
    Skeleton_SetReactionControlTable(actor);

    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    actor->base.saved.privateFlags = instance->actionFlags;

    if (SkeletonInit_TestSkeletonFlags(instance, SKELETON_ACTION_HAS_DEFEAT_PARAM)) {
        SceneActorChase_SetControl(actor, Skeleton_BeginKnockedFlight,
                                   SKELETON_CONTROL_KNOCKED_FLIGHT);
        MonsterInit_SetState(actor, 3, 0, 0);
        SkeletonInit_SetFlags(instance, SKELETON_ACTION_DOWN);
        MonsterInit_SetMotionFlags(actor, 0x1800);
        if (Script_SeekToKeyword(0x70)) {
            actor->base.body.position.x = MonsterInit_ReadHalfword(0);
            actor->base.body.position.y = MonsterInit_ReadHalfword(0);
            actor->base.body.position.z = MonsterInit_ReadHalfword(0);
            actor->base.body.direction = MonsterInit_ReadByte(0);
            SkeletonInit_ReadWidgetRelativePalette(
                (void *)(&((struct SceneActorAnimationTileDrawable *)actor->base.drawable)->tile));
            actor->base.terrainCell =
                MonsterInit_CellIndex(MonsterInit_BodyPosition(&actor->base.body));
            actor->base.groundHeight = MonsterInit_TerrainHeight(
                (actor->base.terrainCell), MonsterInit_BodyPosition(&actor->base.body));
            actor->base.heightOffset = actor->base.body.position.y - actor->base.groundHeight;
            actor->base.body.position.y = actor->base.groundHeight;
        }
    } else if (SkeletonInit_TestSkeletonFlags(instance, SKELETON_ACTION_START_DOWNED)) {
        SceneActorChase_SetControl(actor, SceneActorReaction_TickHiddenTimeout,
                                   SKELETON_CONTROL_DOWNED_WAIT);
        MonsterInit_SetState(actor, 3, 0, 0);
        MonsterInit_SetMotionFlags(actor, 0x1800);
        SkeletonInit_SetFlags(instance, SKELETON_ACTION_DOWN);
    }
    if (MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_SKELETON_SCRIPTED)
        MonsterInit_SetMotionFlags(actor, 0x800);

    SkeletonInit_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Skeleton_Create(void)
{
    void *memory = Heap_Alloc(sizeof(struct Skeleton));
    if (memory != 0) {
        Memory_Clear(memory, sizeof(struct Skeleton));
        if (Skeleton_Init(memory) < 0) {
            Skeleton_Destroy(memory);
            Heap_Free(memory);
        }
    }
}

/* Actor_StepTowardTargetAxis: steps toward a target point along one axis (the larger delta, or the current facing on ties); turns first if the axis changes */

int abs(int);

u32 Actor_StepTowardTargetAxis(struct ChaseActor *actor, struct ActorSprite *target, u32 nearX,
                               u32 nearZ, s32 speed)
{
    struct Golem *state = actor->base.context;
    s32 dx = target->x - actor->base.body.position.x;
    s32 dz = target->z - actor->base.body.position.z;
    u8 angle;

    if (abs(dx) <= nearX && abs(dz) <= nearZ) {
        if (abs(dx) > abs(dz))
            dz = 0;
        else
            dx = 0;
        state->direction68E = Math_Atan2(dx, dz);
        actor->base.body.motion.x +=
            (gSineTable[(state->direction68E + 0x40) & 0xFF] * speed) >> 16;
        actor->base.body.motion.z += (gSineTable[state->direction68E] * speed) >> 16;
        return 1;
    }
    if (dx || dz) {
        if (abs(dx) > abs(dz))
            dz = 0;
        else if (abs(dz) > abs(dx))
            dx = 0;
        else
            switch (((state->direction68E + 0x20) & 0xFF) >> 6) {
                case 0:
                case 2:
                    dz = 0;
                    break;
                default:
                    dx = 0;
                    break;
            }
        angle = Math_Atan2(dx, dz);
        if (angle != state->direction68E) {
            actor->base.body.direction = angle;
            state->direction68E = angle;
            return 1;
        }
        actor->base.body.motion.x += (gSineTable[(angle + 0x40) & 0xFF] * speed) >> 16;
        actor->base.body.motion.z += (gSineTable[angle] * speed) >> 16;
        actor->base.body.direction = angle;
        state->direction68E = angle;
    }
    return 0;
}

s32 SceneActorTerrain_CompareNeighborHeight(s32 cell, s32 height, s32 direction)
{
    s32 slope = -1;
    s32 nextHeight, kind, delta;
    u32 flags;
    switch (direction) {
        case 0:
            ++cell;
            slope = 2;
            break;
        case 1:
            cell += SceneActorTerrain_Width();
            slope = 1;
            break;
        case 2:
            --cell;
            slope = 2;
            break;
        case 3:
            cell -= SceneActorTerrain_Width();
            slope = 1;
            break;
    }
    nextHeight = SceneActorTerrain_GetCell(cell)->shapeAndHeight & 15;
    kind = SceneActorTerrain_GetCell(cell)->shapeAndHeight >> 4;
    flags = ((struct SceneActorChaseTerrainCell *)SceneActorTerrain_GetCell(cell))->flags;
    if (flags & 3) {
        if (nextHeight >= height)
            return 1;
        return 2;
    }
    delta = nextHeight - height;
    if (delta == 1 && kind == slope)
        return 0;
    if (delta == -1 && kind == slope)
        return 0;
    if (delta > 0)
        return 1;
    if (delta < 0)
        return 2;
    return 0;
}

void Skeleton_StepPosition(struct ContactPosition *position, s32 direction)
{
    u16 axisPosition;
    u32 coordinate;

    switch (direction) {
        case 0:
            axisPosition = position->x;
            coordinate = axisPosition;
            coordinate =
                ((coordinate + TERRAIN_CELL_OFFSET_MASK) & ~(u32)TERRAIN_CELL_OFFSET_MASK) +
                TERRAIN_CELL_CENTER_OFFSET;
            position->x = coordinate;
            break;
        case 1:
            axisPosition = position->z;
            coordinate = axisPosition;
            coordinate =
                ((coordinate + TERRAIN_CELL_OFFSET_MASK) & ~(u32)TERRAIN_CELL_OFFSET_MASK) +
                TERRAIN_CELL_CENTER_OFFSET;
            position->z = coordinate;
            break;
        case 2:
            axisPosition = position->x;
            coordinate = axisPosition;
            coordinate =
                ((coordinate - TERRAIN_CELL_OFFSET_MASK) & ~(u32)TERRAIN_CELL_OFFSET_MASK) +
                TERRAIN_CELL_CENTER_OFFSET;
            position->x = coordinate;
            break;
        case 3:
            axisPosition = position->z;
            coordinate = axisPosition;
            coordinate =
                ((coordinate - TERRAIN_CELL_OFFSET_MASK) & ~(u32)TERRAIN_CELL_OFFSET_MASK) +
                TERRAIN_CELL_CENTER_OFFSET;
            position->z = coordinate;
            break;
    }
}

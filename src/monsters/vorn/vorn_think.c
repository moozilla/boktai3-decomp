// Vorn: the original vonthk.c (its __FILE__ string names it).
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/terrain/terrain_sampling.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/motion/scene_actor_availability.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "debug.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/vorn/vorn.h"
#include "scene/directional_script_args.h"
#include "engine/engine.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_registry.h"
#include "script/script_utility.h"
#include "player/player.h"
#include "engine/ram.h"
#include "scene/motion/route_sprite_actor.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/collision/scene_actor_collision.h"
#include "engine/engine_globals.h"
#include "engine/math/rotation_phase.h"
#include "engine/math/scene_vec.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/collision/scene_body_api.h"
#include "engine/video/render.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_group.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "objects/hazards/falling_objects.h"
#include "monsters/ghoul_disc.h"
#include "monsters/vorn/vorn_ai.h"

// confidence=low: repeats delayed animations before dispatching a context script.

struct Vorn;

void Vorn_BeginFleeWithItem(struct Vorn *, u32, const void *, u32);

void Vorn_PlayDelayedRestAnimation(void);

static inline u32 RetryDuration(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    u32 value;
    gRandomIndex = index;
    index *= 2;
    value = *(const u16 *)(index + RANDOM_TABLE_ADDR);
    value &= 31;
    return value + 10;
}

void Vorn_UpdateRestAnimation(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (Chase_TakeArrived(actor)) {
        SceneActorChase_SetControl(actor, Vorn_PlayDelayedRestAnimation, 0x24);
        context->restAnimationRetries = 0;
        context->restAnimationDelay = RetryDuration();
        context->restAnimationCount = 0;
    }
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (actor->base.stepDone) {
        if (context->restAnimationRetries) {
            SceneActorChase_SetControl(actor, Vorn_PlayDelayedRestAnimation, 0x24);
            --context->restAnimationRetries;
            context->restAnimationDelay = RetryDuration();
            ++context->restAnimationCount;
        } else {
            struct Vorn *current = actor->base.context;
            u16 *flags = &current->runFlags;
            s32 mask = ~(VORN_RUN_WITH_ITEM | VORN_RUN_AT_REST);
            *flags &= mask;
            Vorn_BeginFleeWithItem(actor, 1, "vonthk.c", 0x41);
        }
    } else
        actor->base.stateTimer++;
}

// confidence=low: follows a navigation descriptor, switching between acceleration and turning.

u32 NavMesh_ConsumeProbeEvent(u16 *);

u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);

/* State 3 has two phases. Each reports acceleration through a different
 * bit on the controlling Vorn (2 for the descriptor phase, 0x40 for the probe).
 * The probe sets a separate bit on entry. */
enum VornApproach {
    VORN_APPROACH_DESCRIPTOR = 0,
    VORN_APPROACH_PROBE = 1
};

void Vorn_UpdateRunRoute(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    struct Vorn *context = actor->base.context;
    s32 motion;

    SceneActorControl_TakeStateEntry(actor);
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    motion = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    actor->base.animationDurationScale = 32;
    SceneActorTurn_ApplyActorDuration(actor);
    if (!NavMesh_ConsumeProbeEvent(group->route)) {
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, motion)) {
            SceneActorChase_SelectState(actor, 3, VORN_APPROACH_DESCRIPTOR, 0);
            actor->base.stateTimer = 0;
            actor->base.stateEntered = 1;
            {
                u16 approached = VORN_RUN_AT_REST;
                context->runFlags |= approached;
            }
            return;
        }
    } else if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, motion)) {
        Chase_SetBehavior(actor, VORN_ACTION_RUN_TURN);
    }
    actor->base.stateTimer++;
}

// confidence=low: completed action chooses a pursuit callback from context flag one.

void Vorn_UpdateFleeRest(void);

void Vorn_UpdateEvadeWatch(void);

void Vorn_UpdateRunTurn(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (Chase_TakeArrived(actor))
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (actor->base.stepDone) {
        Chase_SetBehavior(actor, VORN_ACTION_RUN_ROUTE);
        if (Chase_Test(context->runFlags, VORN_RUN_WITH_ITEM))
            SelectPursuit(actor, Vorn_UpdateFleeRest, 0x23);
        else
            SelectPursuit(actor, Vorn_UpdateEvadeWatch, 0x25);
    } else
        actor->base.stateTimer++;
}

void Vorn_ClearRouteResumeFlag(struct Vorn *p);

void SceneActorMovement_ResolveRoutePosition(void *);

u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);

// confidence=low: restores route control and movement after an action completes.

void Vorn_WaitForSideStep(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseGroup *group = &context->chase.group;
    if (Chase_TakeArrived(actor)) {
        DEBUG_PRINT();
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if (actor->base.stepDone) {
        struct SceneActorRegistryControl *control;
        u32 actionMask;
        Vorn_ClearRouteResumeFlag(context);
        SceneActorMovement_ResolveRoutePosition(actor);
        control = &group->common.control;
        actionMask = 0x200000;
        if (Chase_Bits32(&actor->base.behaviorFlags, actionMask)) {
            s32 mask;
            u32 *state = &actor->base.statusFlags;
            mask = ~0x1000000;
            *state = mask & *state;
            {
                struct ChaseFlags40 *motion = (void *)&actor->base.motionFlags;
                s32 motionMask = ~0x200;
                motion->bits &= motionMask;
            }
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
        {
            s32 mask = ~0x90;
            actor->base.behaviorFlags = mask & actor->base.behaviorFlags;
        }
        actor->base.animationDurationScale = 64;
        Memory_Clear(group->destination, 8);
        Chase_SetBehavior(actor, VORN_ACTION_ROUTE_ADVANCE);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        MonsterInit_SetMotionControl(actor, actor->base.onAlternateEntry, 1);
    } else
        actor->base.stateTimer++;
}

// confidence=low: accelerates along the route and chooses side-step or turn transitions.

u8 SceneActor_IsFacingNearbyTarget(struct Vorn *);

s32 Callback_InvokeActor(void *, void *);

void SceneActorPhase_SelectLinkedAnimation(void);

void Anim_SetDurationScale(void *, u32);

void Anim_SetFrameDurationScale(void *, u32);

void Vorn_UpdateSideStep(void);

void Vorn_UpdateUphillRun(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    SceneActorAnimation_SelectDirectionalEntry(actor, 1);
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);
    if ((NavMesh_ConsumeProbeEvent(group->route)) == 0) {
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
            Chase_SetBehavior(actor, VORN_ACTION_SIDE_STEP);
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            MonsterInit_SetMotionControl(actor, Vorn_UpdateSideStep, 38);
            actor->base.animationDurationScale = 64;
            group->common.control.timer = 0;
            return;
        }
    } else if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, speed)) {
        Chase_SetBehavior(actor, VORN_ACTION_UPHILL_TURN);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    }
    actor->base.stateTimer++;
}

// confidence=low: Ghoul_WaitForRouteResult's twin; on a route result, resets to behavior 0x13

// and returns control to savedTarget with word104 = entryTarget228.

void Vorn_UpdateUphillTurn(struct ChaseActor *actor)
{
    u8 busy;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    }
    busy = Callback_InvokeActor(actor, actor->base.contactQuery.opaque);
    if (!busy) {
        if (!SceneActorReaction_BeginContactResponse(actor)) {
            if (actor->base.stepDone) {
                Chase_SetBehavior(actor, VORN_ACTION_UPHILL_RUN);
                SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
                MonsterInit_SetMotionControl(actor, actor->base.onAlternateEntry, 1);
            } else
                actor->base.stateTimer++;
        }
    }
}

void Vorn_UpdateRetreatRun(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *nav = &actor->group;
    struct Vorn *control = actor->base.context;
    s32 speed;

    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, SceneActorPhase_SelectLinkedAnimation, 0x27);
        {
            u32 bit = VORN_RUN_RETREAT_STARTED;
            bit |= control->runFlags;
            control->runFlags = bit;
        }
    }
    if (SceneActor_IsFacingNearbyTarget(actor)) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
            return;
        }
        if (SceneActorReaction_BeginContactResponse(actor)) {
            return;
        }
    }
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    actor->base.animationDurationScale = 0x20;
    SceneActorTurn_ApplyActorDuration(actor);
    if (NavMesh_ConsumeProbeEvent(nav->route)) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, nav->route, 0x20, 0x20, speed)) {
            Chase_SetBehavior(actor, VORN_ACTION_RETREAT_TURN);
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            return;
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, nav->route, 0x20, 0x20,
                                                             speed)) {
        SceneActorChase_SelectState(actor, 3, VORN_APPROACH_PROBE, 0);
        actor->base.stateTimer = 0;
        actor->base.stateEntered = 1;
        {
            u16 approached = VORN_RUN_RETREAT_ARRIVED;
            control->runFlags |= approached;
        }
        return;
    }
    actor->base.stateTimer++;
}

/* Tentative phase-control interpretation; names have low confidence. */

void Vorn_UpdateRetreatTurn(struct ChaseActor *p)
{
    if (SceneActorControl_TakeFlag(&p->base.stateEntered)) {
        SceneActorChase_SetControl(p, p->base.onEntry, 2);
    }
    if (SceneActor_IsFacingNearbyTarget(p)) {
        if ((u8)Callback_InvokeActor(p, p->base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(p))
            return;
    }
    if (p->base.stepDone) {
        Chase_SetBehavior(p, VORN_ACTION_RETREAT_RUN);
        SceneActorChase_SetControl(p, p->base.onStanding, 0);
    } else
        ++p->base.stateTimer;
}

void Vorn_UpdateHoldRange(struct ChaseActor *);

void Vorn_UpdateFaceAfterRetreat(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    if (SceneActor_IsFacingNearbyTarget(actor)) {
        if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
            return;
        if (SceneActorReaction_BeginContactResponse(actor))
            return;
    }
    if (actor->base.stepDone) {
        SceneActorChase_SelectState(actor, 3, 1, 0);
        SceneActorChase_ResetStateEntry(actor);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        MonsterInit_SetMotionControl(actor, Vorn_UpdateHoldRange, 40);
    } else
        ++actor->base.stateTimer;
}

void Vorn_UpdateAfterEating(struct ChaseActor *actor)
{
    SceneActorControl_TakeStateEntry(actor);
    if (actor->base.stepDone) {
        struct SceneActorChaseTracking *tracking = &actor->base.tracking;
        u8 mask = 8;
        tracking->flags |= mask;
        Vorn_SelectRecoveryAction((void *)actor, "vonthk.c", 0x19b);
    } else
        ++actor->base.stateTimer;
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
static void (*sVornActionHandlers[])(struct ChaseActor *) = {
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
    Vorn_UpdateRunRoute,
    Vorn_UpdateRunTurn,
    Vorn_UpdateRestAnimation,
    Vorn_WaitForSideStep,
    Vorn_UpdateUphillRun,
    Vorn_UpdateUphillTurn,
    Vorn_UpdateRetreatRun,
    Vorn_UpdateRetreatTurn,
    Vorn_UpdateFaceAfterRetreat,
    Vorn_UpdateAfterEating,
};

void Vorn_InitAttackActionTable(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = (void **)sVornActionHandlers;
}

void Vorn_UpdateGrabSwing(struct ChaseActor *);

u32 Vorn_SelectRetreatRoute(struct ChaseActor *actor, u32 reset);

void Vorn_UpdateGrab(struct ChaseActor *actor)
{
    struct Vorn *vorn = actor->base.context;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        s32 mask = 0x100;
        struct ChaseFlags40 *flags = (void *)&actor->base.motionFlags;
        flags->bits |= mask;
        SceneActorChase_SetControl(actor, Vorn_UpdateGrabSwing, 0x22);
        vorn->grabCooldown = 120;
        {
            u32 mask = 4;
            actor->base.statusFlags |= mask;
        }
    }
    if (actor->base.stepDone) {
        u16 *flags = &actor->base.motionFlags;
        u32 mask = ~0x100;
        *flags = mask & *flags;
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 0);
        Vorn_SelectRetreatRoute(actor, 1);
    } else
        ++actor->base.stateTimer;
}

static void (*sVornBehaviorHandlers[])(struct ChaseActor *) = {
    Vorn_UpdateGrab,
};

void Vorn_InitReactionActionTable(struct ChaseActor *actor)
{
    actor->base.behaviorCallbacks = (void **)sVornBehaviorHandlers;
}

void Vorn_UpdateEating(struct ChaseActor *);

void Vorn_TryBeginEating(struct ChaseActor *actor)
{
    struct Vorn *context = (void *)actor;

    if (!SceneActor_ActionsBlocked(actor) && context->eatPending == 1 &&
        actor->base.controlKind != 0x29 && !SceneActorContact_MotionFlags(actor, 0xE3BF)) {
        u16 *flags;
        if (!TestContext(context, VORN_RUN_EVADING | VORN_RUN_UPHILL, &flags) && SceneActorChase_TestField(flags, VORN_RUN_AT_REST)) {
            Chase_SetBehavior(actor, VORN_ACTION_AFTER_EATING);
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            MonsterInit_SetMotionControl(actor, Vorn_UpdateEating, 0x29);
        }
    }
}

s32 Script_GetKeywordValue(s32, s32);

void Vorn_InitStolenItem(struct Vorn *p)
{
    p->stolenSlot = 0xffff;
    p->stolenItem = -1;
    p->stolenItemState = -1;
    p->eatScript = Script_GetKeywordValue(100, 0);
}

/* Descriptive aliases and object roles are tentative (confidence: low). */

void Sound_PlaySong(u32);

void Vorn_EatStolenItem(struct Vorn *p)
{
    s32 values[4];
    struct DirectionalScriptArgs args;
    u16 *flags;
    s32 mask;
    if (p->eatScript) {
        values[0] = p->chase.base.body.position.x;
        values[1] = p->chase.base.body.position.y;
        values[2] = p->chase.base.body.position.z;
        values[3] = p->stolenItem;
        args.count = 4;
        args.values = values;
        Script_Call(p->eatScript, &args);
        p->stolenSlot = 0xffff;
        p->stolenItem = -1;
        p->stolenItemState = -1;
        p->eatPending = 0;
        flags = &p->runFlags;
        mask = ~VORN_RUN_WITH_ITEM;
        *flags = mask & *flags;
        Sound_PlaySong(0xd6);
    }
}

void Vorn_CallDropScript(struct RoomActor *actor)
{
    s32 values[12];
    struct ScriptUtilityArguments arguments;
    struct Vorn *context;
    if (SceneActorPlacement_ReadFlags32(actor, 0x80000))
        return;
    context = actor->context;
    if (!(u16)actor->dropScript)
        return;
    values[0] = actor->body.position.x;
    values[1] = actor->body.position.y;
    values[2] = actor->body.position.z;
    values[3] = actor->scriptArguments[0];
    values[4] = actor->scriptArguments[1];
    values[5] = actor->scriptArguments[2];
    if (context->stolenSlot < 0) {
        values[6] = -1;
        values[7] = -1;
    } else {
        values[6] = context->stolenItem;
        values[7] = 0;
    }
    values[8] = actor->category;
    values[9] = actor->paletteOffset;
    values[10] = actor->hitAttributes;
    values[11] = -1;
    arguments.count = 12;
    arguments.values = values;
    Script_Call(actor->dropScript, &arguments);
}

s32 Inventory_GetItemPackedState(s32 i);

s32 Inventory_GetItemId(u32);

u8 Vorn_FindItemSlot(s16 *slot, s16 *item, s16 *state, s32 wanted)
{
    s16 i;
    for (i = 0; i <= 15; i++) {
        s32 id = Inventory_GetItemId(i);
        *item = id;
        if (*item < 0)
            continue;
        if (*item != wanted)
            continue;
        *slot = i;
        *state = Inventory_GetItemPackedState(*slot);
        return 1;
    }
    return 0;
}

/* Descriptive aliases and object roles are tentative (confidence: low). */

u8 Vorn_FindItemSlot(s16 *, s16 *, s16 *, s32);

s32 FloatingItemEffect_Spawn(s32, s32, s32, s32, void *, void *, s32, void *);

void Inventory_ClearItemSlot(u32);

static inline u8 busy(struct Vorn *p)
{
    u32 mask = VORN_RUN_WITH_ITEM;
    if (p->runFlags & mask)
        return 1;
    return 0;
}

static inline u8 occupied(struct Vorn *p)
{
    if (busy(p) || p->stolenSlot >= 0)
        return 1;
    return 0;
}

s32 Vorn_StealSolarFruit(struct Vorn *vorn)
{
    struct Vorn *thief = vorn;
    struct ContactPosition pos = gPlayers[0]->body.position;
    pos.y += 200;
    if (occupied(vorn))
        return -1;
    if (!Vorn_FindItemSlot(&vorn->stolenSlot, &vorn->stolenItem, &vorn->stolenItemState, VORN_ITEM_SOLAR_FRUIT))
        return -1;
    if (FloatingItemEffect_Spawn(0, vorn->stolenItem, 3, 0, &pos, &thief->chase.base.body.position, 24, vorn) <
        0) {
        vorn->stolenSlot = 0xffff;
        return -1;
    }
    Inventory_ClearItemSlot(vorn->stolenSlot);
    switch (vorn->stolenItem) {
        case VORN_ITEM_ROTTEN_FRUIT:
        case VORN_ITEM_ROTTEN_MEAT:
        case VORN_ITEM_BAD_MUSHROOM:
            return 0;
    }
    Sound_PlaySong(0x1ce);
    return 1;
}

/* Descriptive aliases and object roles are tentative (confidence: low). */

u8 InventorySlot_PickRandom(s16 *, s16 *, s16 *);

s32 Vorn_StealRandomItem(struct Vorn *vorn)
{
    struct Vorn *thief = vorn;
    struct ContactPosition pos = gPlayers[0]->body.position;
    pos.y += 200;
    if (occupied(vorn))
        return -1;
    if (!InventorySlot_PickRandom(&vorn->stolenSlot, &vorn->stolenItem, &vorn->stolenItemState))
        return -1;
    if (FloatingItemEffect_Spawn(0, vorn->stolenItem, 3, 0, &pos, &thief->chase.base.body.position, 24, vorn) <
        0) {
        vorn->stolenSlot = 0xffff;
        return -1;
    }
    Inventory_ClearItemSlot(vorn->stolenSlot);
    switch (vorn->stolenItem) {
        case VORN_ITEM_ROTTEN_FRUIT:
        case VORN_ITEM_ROTTEN_MEAT:
        case VORN_ITEM_BAD_MUSHROOM:
            return 0;
    }
    Sound_PlaySong(0x1ce);
    return 1;
}

/* Descriptive aliases and object roles are tentative (confidence: low). */

static inline s32 scaled(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -(-x >> 12);
}

void Vorn_PlaceGrabCollider(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    union SceneActorRegistryPackedPosition pos;
    union SceneActorRegistryPackedPosition bounds;
    if (!SceneActor_ActionsBlocked(actor) && actor->base.controlKind == 0x22) {
        pos.position = actor->base.body.position;
        pos.packed.x += scaled(180 * gSineTable[(actor->base.body.direction + 64) & 255]);
        pos.packed.z += scaled(180 * gSineTable[actor->base.body.direction]);
        bounds.packed.x = 64;
        bounds.packed.z = 64;
        bounds.packed.y = 100;
        {
            struct ContactCollider *collider = &context->attackCollider;
            collider->bounds = *(struct ContactPosition *)&bounds;
            Collider_SetPosition(collider, &pos, 0);
        }
    }
}

void Vorn_InitActionCooldown(struct Vorn *p)
{
    p->restAnimationPeriod = 0x78;
    p->restAnimationTimer = 0x78;
}

void Vorn_TryRestAnimation(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    if (!SceneActor_ActionsBlocked(actor) && !blocked(actor) && actor->base.controlKind == 0x23 &&
        active(context)) {
        if (context->restAnimationTimer) {
            context->restAnimationTimer--;
        } else {
            context->restAnimationTimer = context->restAnimationPeriod;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            {
                s32 random = *(u8 *)&gRandomTable[gRandomIndex];
                if (random > 0xBD)
                    Chase_SetBehavior(actor, VORN_ACTION_REST_ANIMATION);
            }
        }
    }
}

void Vorn_InitTimedAction(struct Vorn *p)
{
    p->uphillProbePeriod = 0x78;
    p->uphillProbeDelay = 0x78;
    p->sideStepDuration = 0xf0;
    p->uphillRouteId = Script_GetKeywordValue(0x68, -1);
}

void Vorn_ClearRouteResumeFlag(struct Vorn *p)
{
    u16 *flags = &p->runFlags;
    u32 mask = ~VORN_RUN_UPHILL;
    *flags = mask & *flags;
}

void Route_Start(struct SceneActorRegistryRoute *, u32, u32, u32);

u8 *Path_GetPointData(void *);

s32 Mod(s32, s32);

struct RouteSelectionPosition {
    u32 x : 16, y : 16, z : 16;
};

static inline s32 randomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}

union RouteSelectionCandidate {
    struct RouteSpriteRoute route;
    struct SceneActorRouteCursor actor;
};

void SceneActor_SelectDistantRoutePoint(struct Vorn *p, struct ContactPosition *out,
                                        struct ContactPosition *origin, s32 limit)
{
    struct RoomActor *actor = &p->chase.base;
    struct RouteSpriteRoute route;
    union RouteSelectionCandidate candidate;
    struct RouteSelectionPosition delta;
    s32 best;
    s32 selected;
    s32 i;

    Route_Start(&route, p->uphillRouteId, 0, 0);
    best = 0;
    selected = -1;
    i = 0;
    for (; i < route.resource->pointCount; i++) {
        s32 distance;
        candidate.route.current =
            (struct RouteSpriteRoutePoint *)Path_GetPointData(route.resource) + i;
        *(struct ContactPosition *)&delta = *origin;
        {
            u16 x = candidate.actor.point->x - delta.x;
            ((u32 *)&delta)[0] = (((u32 *)&delta)[0] & 0xffff0000) | x;
        }
        {
            u16 z = candidate.actor.point->z - delta.z;
            ((u32 *)&delta)[1] = (((u32 *)&delta)[1] & 0xffff0000) | z;
        }
        distance = ((struct ContactPosition *)&delta)->x * ((struct ContactPosition *)&delta)->x +
                   ((struct ContactPosition *)&delta)->z * ((struct ContactPosition *)&delta)->z;
        if (distance <= limit && best < distance) {
            selected = i;
            best = distance;
        }
    }
    if (!best) {
        selected = Mod(randomValue(), route.resource->pointCount);
    }
    route.index = selected;
    route.ended = 0;
    route.current = (struct RouteSpriteRoutePoint *)Path_GetPointData(route.resource);
    route.current += route.index;
    out->x = route.current->x;
    out->y = actor->groundHeight;
    out->z = route.current->z;
}

static inline s32 Height(struct ContactPosition *p)
{
    s32 cell = SceneActorTerrain_GetCellIndex(p);
    u32 kind;
    s32 height;
    struct TerrainCell *properties = SceneActorTerrain_GetCell(cell);
    kind = properties->shapeAndHeight >> 4;
    height = (properties->shapeAndHeight & 15) << 8;
    if (kind == 1)
        goto slopeZ;
    if (kind == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= ((u8 *)p)[4];
    goto done;
slopeX:
    height -= ((u8 *)p)[0];
done:
    return height;
}

// confidence=low: biases turn weights toward a neighboring cell with higher terrain.

u8 Vorn_SelectUphillTurn(void *contextIn, void *positionIn)
{
    struct Vorn *context = contextIn;
    struct ContactPosition *position = positionIn;
    struct ContactPosition probe;
    s32 height, heightX, heightZ;
    s32 result;
    height = Height(position);
    probe = *position;
    probe.x += 256;
    heightX = Height(&probe);
    probe = *position;
    probe.z += 256;
    heightZ = Height(&probe);
    if (heightX - height > 0) {
        context->uphillPosition.x += 110;
        context->uphillPosition.z += 100;
        context->axis = 0;
        result = 1;
    } else if (heightZ - height <= 0) {
        result = 0;
    } else {
        context->uphillPosition.x += 100;
        context->uphillPosition.z += 110;
        context->axis = 1;
        result = 1;
    }
    return result;
}

void SceneActor_SelectDistantRoutePoint(struct Vorn *p, struct ContactPosition *out,
                                        struct ContactPosition *origin, s32 limit);

u8 Vorn_SelectUphillTurn(void *, void *);

// confidence=low: periodically probes uphill destinations and queues a delayed route action.

inline static u32 Chase_Bits32_1(struct ChaseActor *actor_, u32 mask)
{
    u32 *field = &actor_->base.behaviorFlags;
    return (*field) & mask;
}

static inline u32 Vorn_GetRandomBits(u32 mask)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    return ((const u16 *)0x0203B400)[index] & mask;
}

void Vorn_TryUphillRoute(struct ChaseActor *actor)
{
    struct Vorn *context = actor->base.context;
    struct SceneActorChaseGroup *group = &context->chase.group;
    u16 *flags;
    struct ContactPosition *point;
    if (SceneActor_ActionsBlocked(actor))
        return;
    if (SceneActorContact_MotionFlags(actor, 0xE3BF))
        return;
    if (Chase_Bits32_1(actor, 16))
        return;
    if (actor->base.controlKind != 1)
        return;
    if (ContextFlags(context, VORN_RUN_ANY_MODE, &flags))
        return;
    if (context->uphillProbeDelay) {
        --context->uphillProbeDelay;
        return;
    }
    context->uphillProbeDelay = context->uphillProbePeriod;
    if (((s32)Vorn_GetRandomBits(255)) <= 189)
        return;
    if (SceneActorChase_TestField(flags, VORN_RUN_ANY_MODE))
        return;
    point = &context->uphillPosition;
    SceneActor_SelectDistantRoutePoint(context, point, &actor->base.body.position,
                                       0x400000);
    if (!Vorn_SelectUphillTurn(context, point))
        return;
    if (!Chase_TryRoute(actor, context->chase.group.route,
                        &actor->base.body.position, point)) {
        Callback_InvokeActor(actor, context->chase.group.fallback);
        return;
    }
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    Chase_SetState_1(actor, 3, 1);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    {
        u32 duration = (((u16)Vorn_GetRandomBits(0xFFFF)) & 15) + 30;
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 19, duration);
    }
    {
        u16 mask = VORN_RUN_UPHILL;
        *flags = mask | (*flags);
    }
}

void SceneActorControl_OnIdle(u8 *);

void Vorn_BeginGrab(struct ChaseActor *actor)
{
    SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0x10);
    Chase_SetState(actor, 0, 2, 0);
}

void Vorn_BeginGrab(struct ChaseActor *actor);

u8 Vorn_BeginEvade(struct Vorn *actor, u32 reset);

void Vorn_SelectRecoveryAction(struct Vorn *actor, const u8 *unusedTable, u32 unusedCue)
{
    struct Vorn *context = actor->chase.base.context;
    if (context->otherVornEvading) {
        if (SceneActor_IsFacingNearbyTarget(actor))
            Vorn_BeginGrab(&actor->chase);
        else
            Vorn_SelectRetreatRoute(&actor->chase, 1);
    } else
        Vorn_BeginEvade(actor, 1);
}

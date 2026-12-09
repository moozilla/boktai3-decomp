// Vorn: the original vonfind.c (its __FILE__ string names it).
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

void SceneActorReaction_PlayAnimationBUntilComplete(void);

void SceneActorBehavior_CallActionScript(struct RoomActor *actor);

void Vorn_SelectRecoveryAction(struct Vorn *, const u8 *, u32);

void Vorn_UpdateScriptedAction(struct ChaseActor *actor)
{
    if (Chase_TakeArrived(actor)) {
        Chase_SetCtl(actor, SceneActorReaction_PlayAnimationBUntilComplete, 10);
        actor->base.body.direction = actor->base.tracking.heading;
        SceneActorBehavior_CallActionScript(&actor->base);
    }
    if (actor->base.stepDone) {
        u16 *h = &actor->group.common.gate.flags;
        u32 flag = 4;
        flag |= *h;
        *h = flag;
        {
            u32 flag = 0x80;
            flag |= actor->base.motionFlags;
            actor->base.motionFlags = flag;
        }
        actor->group.common.gate.counter = actor->group.common.gate.duration;
        Vorn_SelectRecoveryAction(actor, "vonfind.c", 0x27);
    } else {
        actor->base.counter2AC++;
    }
}

/* Queue pursuit, a home route, or the short waiting response after the delay. */

void Vorn_QueueDelayedResponse(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    SceneActorControl_TakeStateEntry(actor);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((u8)SceneActorReaction_BeginContactResponse(actor))
        return;
    if ((s32)actor->base.counter2AC > 60) {
        SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
        SceneActorChase_SetState(actor, 3, 1, 0);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        if (SceneActorChase_MotionFlags(actor, 0x80)) {
            SceneActorDelay_Prepare((void *)&group->saved, group->common.gate.control, 12, 30);
            SceneActorChase_Arrive(actor);
        } else if (SceneActorTurn_ActorFlags(actor, 0x10)) {
            SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 7, 30);
            SceneActorChase_SnapToRoute(group->destination, &group->homeRoute);
            if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                          group->destination)) {
                SceneActorChase_SetControl(actor, SceneActorControl_OnIdle, 0);
                SceneActorChase_SetState(actor, 3, 0, 0);
            } else
                group->destination->pad = 1;
        } else {
            SceneActorDelay_Prepare((void *)&group->saved, actor->base.onAlternateEntry, 2, 30);
            actor->base.field2C2 = 64;
        }
        return;
    }
    actor->base.counter2AC++;
}

static void (*sVornAltBehaviorHandlers[])(struct ChaseActor *) = {
    Vorn_UpdateScriptedAction,
    Vorn_QueueDelayedResponse,
};

void Vorn_InitSpecialActionTable(struct ChaseActor *actor)
{
    actor->base.alternateBehaviorCallbacks = (void **)sVornAltBehaviorHandlers;
}

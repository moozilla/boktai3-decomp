#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_reset.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

void CentipedeBody_UpdateSpreadWindup(void);
void Centipede_SelectWanderRoute(struct ChaseActor *);
void SceneActorPlacement_UpdateFlaggedResponse(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, CentipedeBody_UpdateSpreadWindup, 38);
        MonsterInit_SetStatusFlags(actor, 0x100000);
        Sound_PlaySong(0x19B);
    }
    if (actor->base.controlKind == 39 &&
        (u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
        SceneActorTerrain_EnterState(actor, 0, 2, 0);
    } else if (actor->base.stepDone) {
        Centipede_SelectWanderRoute(actor);
        SceneActorTerrain_EnterState(actor, 0, 0, 2);
        {
            u32 *flags = &actor->base.statusFlags;
            u32 mask = ~0x100000;
            *flags &= mask;
        }
    } else {
        actor->base.stateTimer++;
    }
}

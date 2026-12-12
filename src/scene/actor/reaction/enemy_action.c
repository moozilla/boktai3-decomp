// Enemy delayed restoration: the original eneact.c (its __FILE__ string names it). One copy
// of the literal "eneact.c" is read by all three functions, so they were one file.
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_restoration.h"

void SceneActorReaction_RestoreAfterDelay(struct ChaseActor *actor, s32 frame)
{
    if (actor->group.response.timed.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.response.timed.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.response.timed.state,
                                     actor->group.response.timed.phase,
                                     actor->group.response.timed.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.response, "eneact.c", 0x74);
    }
}

/* Clears restart while the delayed reaction is in progress. */

void SceneActorReaction_RestoreAndClearRestart(struct ChaseActor *actor, s32 frame)
{
    actor->base.restart = 0;
    if (actor->group.response.timed.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.response.timed.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.response.timed.state,
                                     actor->group.response.timed.phase,
                                     actor->group.response.timed.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.response, "eneact.c", 0x8B);
    }
}

void SceneActorReaction_RestoreAlternateAfterDelay(struct ChaseActor *actor, s32 frame)
{
    if (actor->group.response.timed.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.response.timed.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.response.timed.state,
                                     actor->group.response.timed.phase,
                                     actor->group.response.timed.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.response, "eneact.c", 0xA0);
    }
}

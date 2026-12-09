// Enemy delayed restoration: the original eneact.c (its __FILE__ string names it). One copy
// of the literal "eneact.c" is read by all three functions, so they were one file.
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_restoration.h"

void SceneActorReaction_RestoreAfterDelay(struct ChaseActor *actor, s32 frame)
{
    if (actor->group.restoration.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.restoration.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.restoration.state,
                                     actor->group.restoration.phase,
                                     actor->group.restoration.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.saved, "eneact.c", 0x74);
    }
}

/* Clears restart while the delayed reaction is in progress. */

void SceneActorReaction_RestoreAndClearRestart(struct ChaseActor *actor, s32 frame)
{
    actor->base.restart = 0;
    if (actor->group.restoration.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.restoration.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.restoration.state,
                                     actor->group.restoration.phase,
                                     actor->group.restoration.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.saved, "eneact.c", 0x8B);
    }
}

void SceneActorReaction_RestoreAlternateAfterDelay(struct ChaseActor *actor, s32 frame)
{
    if (actor->group.restoration.threshold <= frame) {
        SceneActorTerrain_InstallControl(actor, actor->group.restoration.control, 14);
        SceneActorTerrain_EnterState(actor, actor->group.restoration.state,
                                     actor->group.restoration.phase,
                                     actor->group.restoration.behavior);
        SceneActorReaction_ResetResponseState(&actor->group.saved, "eneact.c", 0xA0);
    }
}

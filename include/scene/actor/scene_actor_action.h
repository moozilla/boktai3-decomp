#ifndef GUARD_SCENE_ACTOR_ACTION_H
#define GUARD_SCENE_ACTOR_ACTION_H

#include "scene/motion/scene_actor_gate.h"

void SceneActorAttachment_ReplaceResponseSlot(struct ChaseActor *actor, u8 kind, u8 event,
                                              u8 category);
void SceneActorBehavior_CallActionScript(struct RoomActor *actor);

static inline void SceneActorChase_StartScriptedAction(struct ChaseActor *actor)
{
    actor->base.body.direction = actor->base.tracking.heading;
    SceneActorAttachment_ReplaceResponseSlot(actor, 0, 0, actor->base.category);
    SceneActorBehavior_CallActionScript(&actor->base);
    SceneActorChase_ArmGate(actor);
}

#endif

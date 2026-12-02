#include "global.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "monsters/chase_actor.h"

void SceneActor_UpdateActiveCallbacks(struct ChaseActor *);

u32 Centipede_InitPlayerReference(struct ChaseActor *actor)
{
    SceneActorChase_TrackPlayer(actor);
    SceneActor_UpdateActiveCallbacks(actor);
    return 0;
}

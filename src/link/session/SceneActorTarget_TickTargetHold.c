#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
// decrements the control hold counter field14 and clears targetId when it runs out

// confidence=low: counts down control.field14, then clears control.targetId once it has expired.
void SceneActorTarget_TickTargetHold(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (group->common.control.field14)
        group->common.control.field14--;
    else
        group->common.control.targetId = 0;
}

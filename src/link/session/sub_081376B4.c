#include "scene/motion/scene_actor_position_search.h"
#include "monsters/chase_actor.h"

// confidence=low: resolves a tagged stimulus position and, for tag 0xB546, snaps it to a reachable neighbour.
u32 sub_081376B4(struct ChaseActor *actor, struct ContactPosition *position, s32 index)
{
    u32 tag = SceneStimulus_GetTaggedPosition(position, (s8)index);
    if (tag == 0xB546)
        SceneActorAttachment_FindReachableNeighbor(&actor->base.body, actor->group.route, position,
                                                   position);
    return tag;
}

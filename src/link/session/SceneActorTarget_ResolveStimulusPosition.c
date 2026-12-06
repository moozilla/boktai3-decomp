#include "scene/motion/scene_actor_position_search.h"
#include "monsters/chase_actor.h"
// reads a tagged stimulus position and for tag 0xB546 snaps it to a reachable neighbor; returns the tag; called by SceneActorTarget_ApproachNearestStimu

// confidence=low: resolves a tagged stimulus position and, for tag 0xB546, snaps it to a reachable neighbour.
u32 SceneActorTarget_ResolveStimulusPosition(struct ChaseActor *actor,
                                             struct ContactPosition *position, s32 index)
{
    u32 tag = SceneStimulus_GetTaggedPosition(position, (s8)index);
    if (tag == 0xB546)
        SceneActorAttachment_FindReachableNeighbor(&actor->base.body, actor->group.route, position,
                                                   position);
    return tag;
}

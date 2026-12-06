#include "global.h"
#include "monsters/chase_actor.h"
// zeros the control target id field14 and timer and clears the actor tracking target

// confidence=low: clears the control's timer and counters and the actor's tracked target.
void SceneActorTarget_ClearTrackingTarget(struct ChaseActor *actor,
                                          struct SceneActorRegistryControl *control)
{
    control->targetId = 0;
    control->field14 = 0;
    control->timer = 0;
    actor->base.tracking.target = NULL;
}

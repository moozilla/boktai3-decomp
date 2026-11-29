#include "global.h"
#include "monsters/chase_actor.h"

// confidence=low: clears the control's timer and counters and the actor's tracked target.
void sub_08136F48(struct ChaseActor *actor, struct SceneActorRegistryControl *control)
{
    control->targetId = 0;
    control->field14 = 0;
    control->timer = 0;
    actor->base.tracking.target = NULL;
}

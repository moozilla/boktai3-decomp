#include "monsters/centipede/centipede_body.h"

void Centipede_InitSegmentUpdateState(struct ChaseActor *actor)
{
    struct TentacleBody *body = actor->base.context;
    body->trailShiftPeriod = 1;
}

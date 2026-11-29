#include "monsters/centipede/centipede_body.h"

void Centipede_AdvanceMotionPhase(struct ChaseActor *actor, s32 speed)
{
    if (speed != 0) {
        struct TentacleBody *body = actor->base.context;
        body->unknown8D2 += 4;
    }
}

#include "monsters/centipede/centipede_body.h"

void Centipede_AssignSegmentPhases(void *context)
{
    struct TentacleBody *body = context;
    s32 i;
    s32 phase = 0;
    for (i = 0; i < body->segmentCount; i++) {
        if (!CentipedeSpread_Test(&body->segments[i],
                                  TENTACLE_SEGMENT_REMOVED | TENTACLE_SEGMENT_MARKED)) {
            body->segments[i].animation.sequence.index = phase;
            phase++;
            if (phase > 3)
                phase = 0;
        }
    }
}

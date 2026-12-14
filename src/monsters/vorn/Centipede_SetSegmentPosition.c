// COMPILER: old_agbcc
#include "global.h"
#include "monsters/centipede/centipede_body.h"

/* Centipede_SetSegmentPosition: Copies a position into an indexed segment entry used by the position trail */

void Centipede_SetSegmentPosition(struct TentacleBody *body, s32 i, struct ContactPosition *pos)
{
    body->segments[i].sprite.position = *pos;
}

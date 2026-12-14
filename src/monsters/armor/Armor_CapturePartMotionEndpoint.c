#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_CapturePartMotionEndpoint(struct ArmorLaunchPart *p)
{
    p->target.x = p->position.x;
    p->target.y = p->position.y;
    p->target.z = p->position.z;
    p->delta.x = p->target.x - p->start.x;
    p->delta.y = p->target.y - p->start.y;
    p->delta.z = p->target.z - p->start.z;
}

#include "bosses/vanargand/sprite_trail.h"

void Vector3_AddComponents(struct TrailVector *destination, struct TrailVector *a,
                           struct TrailVector *b)
{
    destination->x = a->x + b->x;
    destination->y = a->y + b->y;
    destination->z = a->z + b->z;
}

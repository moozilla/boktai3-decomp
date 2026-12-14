#include "bosses/vanargand/sprite_trail.h"

void Vector3_AddComponents(struct TrailVector *destination, struct TrailVector *left,
                           struct TrailVector *right)
{
    destination->x = left->x + right->x;
    destination->y = left->y + right->y;
    destination->z = left->z + right->z;
}

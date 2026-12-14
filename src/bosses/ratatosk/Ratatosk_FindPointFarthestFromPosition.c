#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

struct ContactPosition *Ratatosk_FindPointFarthestFromPosition(struct Ratatosk *self,
                                                               struct ContactPosition *position)
{
    u32 maximum = 0;
    s32 selected = -1;
    s32 i = 0;
    s32 x = position->x;
    s32 z = position->z;
    while (i < 9) {
        s32 dx = self->points[i].x - x;
        s32 dz = self->points[i].z - z;
        u32 distance = dx * dx + dz * dz;
        if (distance >= maximum) {
            selected = i;
            maximum = distance;
        }
        i++;
    }
    if (selected == -1)
        return NULL;
    return &self->points[selected];
}

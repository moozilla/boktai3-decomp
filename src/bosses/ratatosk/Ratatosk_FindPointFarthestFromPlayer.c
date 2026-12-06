#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
// Returns the index of the orb point with the largest player distance
// Returns the index of the orb point with the largest anchor distance
// Returns the orb point index maximizing player distance plus anchor distance
// Returns a pointer to the movement point nearest the given position in XZ or NULL

s32 Ratatosk_FindPointFarthestFromPlayer(struct Ratatosk *self)
{
    s32 selected = -1;
    u32 maximum = 0;
    s32 i;

    for (i = 0; i < 9; i++) {
        if (self->orbPoints[i].distance >= maximum) {
            maximum = self->orbPoints[i].distance;
            selected = i;
        }
    }
    return selected;
}

s32 Ratatosk_FindPointFarthestFromReference(struct Ratatosk *self)
{
    s32 selected = -1;
    u32 maximum = 0;
    s32 i;

    for (i = 0; i < 9; i++) {
        if (self->orbPoints[i].anchorDistance >= maximum) {
            maximum = self->orbPoints[i].anchorDistance;
            selected = i;
        }
    }
    return selected;
}

s32 Ratatosk_FindPointFarthestFromBoth(struct Ratatosk *self)
{
    s32 selected = -1;
    u32 maximum = 0;
    s32 i;

    for (i = 0; i < 9; i++) {
        u32 total = self->orbPoints[i].distance + self->orbPoints[i].anchorDistance;

        if (total >= maximum) {
            maximum = total;
            selected = i;
        }
    }
    return selected;
}

struct ContactPosition *Ratatosk_GetPointNearestPosition(struct Ratatosk *self,
                                                         struct ContactPosition *position)
{
    s32 selected = -1;
    u32 minimum = -1;
    s32 i = 0;
    s32 x = position->x;
    s32 z = position->z;

    for (; i < 9; i++) {
        s32 dx = self->points[i].x - x;
        s32 dz = self->points[i].z - z;
        u32 distance = dx * dx + dz * dz;

        if (distance <= minimum) {
            selected = i;
            minimum = distance;
        }
    }
    if (selected == -1)
        return NULL;
    return &self->points[selected];
}

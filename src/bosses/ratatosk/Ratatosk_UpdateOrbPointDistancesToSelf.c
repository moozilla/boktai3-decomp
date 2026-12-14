#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* Every 30 frames (Ratatosk_UpdateAnimatedPosition): the squared distance on the ground from
 * the boss to each of the nine sun-orb points. The ROM walks the point and its distance as two
 * pointers stepping one slot at a time. */
void Ratatosk_UpdateOrbPointDistancesToSelf(struct Ratatosk *p)
{
    struct ContactPosition *position = &p->animation.position;
    u32 *distance = &p->orbPoints[0].anchorDistance;
    s32 i = 8;
    struct ContactPosition *point = &p->orbPoints[0].position;
    do {
        s32 x = point->x - position->x;
        s32 z = point->z - position->z;
        *distance = x * x + z * z;
        distance = (u32 *)((u8 *)distance + sizeof(struct RatatoskSlot));
        point = (struct ContactPosition *)((u8 *)point + sizeof(struct RatatoskSlot));
        i--;
    } while (i >= 0);
}

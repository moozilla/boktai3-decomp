#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* The front collider's contact callback (Ratatosk_InitFrontCollider): note the touch for this
 * frame; the collider update clears it. */
void Ratatosk_OnFrontCollision(struct ContactCollider *hit, struct ContactCollider *other,
                               struct Ratatosk *owner)
{
    owner->frontContact = 1;
}

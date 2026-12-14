#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

/* The original returns a value but has no return statement: it passes on whatever Anim_Remove
 * (a void function) left in r0. Ratatosk_Destroy, the only caller, ignores it. */
u32 Ratatosk_RemoveAnimation(struct Ratatosk *p)
{
    Anim_Remove(&p->animation);
#ifdef UBFIX
    return 0;
#endif
}

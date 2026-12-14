#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateInactiveWait(struct Ratatosk *p)
{
    Ratatosk_ConsumeActionEntry(p);
    p->base.actionTimer++;
}

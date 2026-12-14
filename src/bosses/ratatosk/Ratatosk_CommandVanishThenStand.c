#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandVanishThenStand(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_VANISH);
    }
    if (p->base.actionFinished) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_STAND);
        Trigger_ConsumePending(&p->base.messages, 1);
    } else
        p->base.actionTimer++;
}

#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandPoseVariant(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_POSE_VARIANT);
    }
    if (p->actionFinished)
        Trigger_ConsumePending(&p->receiver, 1);
    else
        p->actionTimer++;
}

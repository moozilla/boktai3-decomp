#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
#include "engine/engine.h"

void Ratatosk_CommandChakramPoseShort(struct Ratatosk *p)
{
    if (Ratatosk_ConsumeActionEntry(p)) {
        Ratatosk_SetAnimation(p, RATATOSK_MOVE_CHAKRAM_POSE_SHORT);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages, 1);
}

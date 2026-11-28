#include "objects/pile_driver/pile_driver_subject_playback.h"
void PileDriverSubject_TickAppearing(struct PileDriverSubject *subject)
{
    if (subject->appearDelay)
        subject->appearDelay--;
    else {
        subject->drawable.flags &= ~1;
        subject->collider.flags &= ~4;
        subject->drawable.priority = 2;
        Anim_SetSequence(&subject->sequence, subject->sequenceResource, 0, subject->sequenceRow,
                         subject->sequenceVariant);
        if (PileDriverSubject_StepPlayback(subject)) {
            Collider_Refresh(&subject->collider);
            PileDriverSubject_SetState(subject, 2);
        }
    }
}

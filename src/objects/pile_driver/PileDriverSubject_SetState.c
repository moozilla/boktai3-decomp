#include "objects/pile_driver/pile_driver_subject.h"
void PileDriverSubject_SetState(struct PileDriverSubject *subject, u32 state)
{
    subject->state = state;
    subject->stateFrame = 0;
    subject->update = gPileDriverSubjectStateHandlers[subject->state];
    if (subject->state == 3)
        Sound_PlaySong(0xFB);
    else if (subject->state == 5)
        Sound_PlaySong(0xFC);
}

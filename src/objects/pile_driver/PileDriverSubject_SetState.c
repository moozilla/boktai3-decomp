#include "objects/pile_driver/pile_driver_subject.h"
void PileDriverSubject_TickAppearing(struct PileDriverSubject *);
void PileDriverSubject_TickIdle(struct PileDriverSubject *);
void PileDriverSubject_TickActivating(struct PileDriverSubject *);
void PileDriverSubject_TickActive(struct PileDriverSubject *);
void PileDriverSubject_TickDeparting(struct PileDriverSubject *);
void PileDriverSubject_TickResetDelay(struct PileDriverSubject *);
void PileDriverSubject_UpdateTimedEffect(struct PileDriverSubject *);
static void (*sPileDriverSubjectStateHandlers[])(struct PileDriverSubject *) = {
    PileDriverSubject_TickInactive,   PileDriverSubject_TickAppearing,
    PileDriverSubject_TickIdle,       PileDriverSubject_TickActivating,
    PileDriverSubject_TickActive,     PileDriverSubject_TickDeparting,
    PileDriverSubject_TickResetDelay, PileDriverSubject_UpdateTimedEffect,
};

void PileDriverSubject_SetState(struct PileDriverSubject *subject, u32 state)
{
    subject->state = state;
    subject->stateFrame = 0;
    subject->update = sPileDriverSubjectStateHandlers[subject->state];
    if (subject->state == 3)
        Sound_PlaySong(0xFB);
    else if (subject->state == 5)
        Sound_PlaySong(0xFC);
}

#include "objects/pile_driver/pile_driver_subject_tail.h"
s32 PileDriverSubject_Update(struct PileDriverSubject *subject)
{
    if (subject->state)
        PileDriverSubject_KeepPlayerOutside(subject);
    if (subject->timer)
        subject->timer--;
    if (subject->contactCooldown)
        subject->contactCooldown--;
    subject->update(subject);
    PileDriverSubject_UpdatePaletteBank(subject);
    if (subject->hold) {
        u32 mode = gPileDriver->paletteMode;
        if (mode) {
            if (subject->state != 4)
                subject->hold = 0;
            else {
                subject->collider.cost = 0;
                subject->hold--;
            }
        } else
            subject->hold = mode;
    }
    return 0;
}

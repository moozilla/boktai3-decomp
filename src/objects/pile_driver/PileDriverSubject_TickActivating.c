#include "objects/pile_driver/pile_driver_subject_playback.h"
void PileDriverSubject_TickActivating(struct PileDriverSubject *owner)
{
    if (owner->kind) {
        if (owner->sequence.index == 5 && owner->sequence.elapsed == 0)
            owner->paletteBank = 0x24D;
        else if (owner->sequence.index > 5) {
            if (owner->unknownEE)
                owner->paletteBank = 0x24E;
            else
                owner->paletteBank = 0x24D;
        }
    } else if (owner->sequence.index == 5 && owner->sequence.elapsed == 0)
        owner->paletteBank = 0x24D;
    Anim_SetSequence(&owner->sequence, owner->sequenceResource, 2, owner->sequenceRow,
                     owner->sequenceVariant);
    if (PileDriverSubject_StepPlayback(owner)) {
        owner->changed = 1;
        PileDriverSubject_SetState(owner, 4);
    }
}

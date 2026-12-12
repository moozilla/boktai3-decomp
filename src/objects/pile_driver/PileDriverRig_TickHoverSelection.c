#include "objects/pile_driver/pile_driver_rig.h"
#include "engine/math/random.h"

static inline s32 quarter(s32 value)
{
    return value >= 0 ? value >> 2 : -((-value) >> 2);
}

void PileDriverRig_TickHoverSelection(struct PileDriverRig *rig)
{
    u16 sample;

    rig->colliderHold = 16;
    rig->position.x = quarter(rig->position.x * 3 + rig->origin.x);
    sample = Random_NextSample();
    rig->position.y = rig->origin.y + ((sample & 63) + 128);
    rig->position.z = quarter(rig->position.z * 3 + rig->origin.z);

    if (rig->stateFrame < 300)
        rig->stateFrame++;
    if (rig->stateFrame >= 60) {
        if (--rig->selectionTimer == 0) {
            rig->selectionTimer = Mod(Random_NextSample(), 300) + 300;
            rig->selectedSubject = PileDriverRig_SelectActiveSubject(rig);
            if (rig->selectedSubject >= 0) {
                PileDriverRig_InitMovement(rig);
                if (rig->selectedSubject == 0)
                    rig->angle = 1920;
                else if (rig->selectedSubject == 1)
                    rig->angle = 3968;
                else if (rig->selectedSubject == 2)
                    rig->angle = 3200;
                else
                    rig->angle = 1152;
                PileDriverRig_SetState(rig, 4);
            }
        } else if (rig->stateFrame >= 300) {
            PileDriverRig_BeginWandering(rig);
        }
    }
}

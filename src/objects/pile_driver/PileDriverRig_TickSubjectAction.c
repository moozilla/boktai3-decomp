#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig.h"
void PileDriverRig_TickSubjectAction(struct PileDriverRig *rig)
{
    if (PileDriverRig_IsSubjectState(rig, rig->selectedSubject, 4)) {
        if (((((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR)) >> 3) & 3) ==
            0)
            SparkParticle_Spawn(&rig->position, 1, &rig->payloadA, 0, 0, 0, 1, 2);
        if (++rig->stateFrame > 89) {
            PileDriverRig_SetSubjectState(rig, rig->selectedSubject, 5);
            PileDriverRig_RandomizeMovement(rig);
            PileDriverRig_SetState(rig, 3);
        } else
            PileDriverRig_RequestSubject(rig, rig->selectedSubject, 5);
    } else {
        PileDriverRig_RandomizeMovement(rig);
        PileDriverRig_SetState(rig, 3);
    }
}

#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig.h"
s32 PileDriverRig_SelectActiveSubject(struct PileDriverRig *rig)
{
    struct SceneRigParentView *parent = (void *)rig->parent;
    s32 count = PileDriverRig_GetActiveCount(rig);
    s32 i, selected;
    if (count == 0)
        return -1;
    selected =
        Mod((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) >> 4, count);
    for (i = 0; i < parent->subjectCount; i++) {
        if (parent->subjects[i]->state == 4) {
            if (selected == 0)
                return i;
            selected--;
        }
    }
    return -1;
}

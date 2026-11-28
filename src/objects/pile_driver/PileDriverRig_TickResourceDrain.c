#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig.h"
#include "objects/pile_driver/pile_driver_rig.h"
void PileDriverRig_TickResourceDrain(struct PileDriverRig *rig)
{
    struct SceneRigParentView *parent = (void *)rig->parent;
    s32 count = PileDriverRig_GetActiveCount(rig), mode = PileDriverRig_GetParentMode(rig);
    if (count > 0 && mode > 0) {
        s32 rate = 0, drain = 0;
        if (rig->state == 2) {
            rate = count * mode * 4;
            if ((((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) >> 3) & 1) ==
                0) {
                SparkParticle_Spawn(&rig->position, 1, rig->payloadA, 0, 0, 0, 2, 1);
            }
        } else if ((u16)(rig->state - 3) <= 2 || rig->state == 7) {
            rate = count * mode;
            if ((((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) >> 3) & 7) ==
                0) {
                SparkParticle_Spawn(&rig->origin, 1, rig->payloadB, 0, 0, 0, 2, 1);
            }
        }
        if (rate > 0) {
            rate = Div(parent->resourceScale * rate, 100);
            if (rate <= 0)
                rate = 1;
        }
        if ((rig->resourceAccumulator += rate) > 40) {
            drain += Div(rig->resourceAccumulator, 40);
            rig->resourceAccumulator -= drain * 40;
        }
        if (gGameState->unk618 <= drain)
            gGameState->unk618 = 0;
        else
            gGameState->unk618 -= drain;
        {
            u32 stage = gPileDriver->warningStage;
            if (stage == 0 && gGameState->unk618 <= gGameState->unk61C >> 2) {
                gPileDriver->warningStage = 1;
                if (gPileDriver->warningSounds[gPileDriver->warningStage])
                    Sound_PlaySong(gPileDriver->warningSounds[gPileDriver->warningStage]);
                ScreenTransition_SendCommand(0, 4, 31, 31, 31, 8191, stage);
                PileDriver_CallPendingScript(gPileDriver, 4);
            }
        }
    }
}

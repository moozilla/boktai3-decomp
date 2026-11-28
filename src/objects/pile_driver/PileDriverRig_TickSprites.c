#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig.h"
#include "player/cutscene/player_cue_sequence.h"
void PileDriverRig_TickPrimarySprites(struct PileDriverRig *, u32);
void PileDriverRig_TickSecondarySprites(struct PileDriverRig *, u32);
void PileDriverRig_TickSprites(struct PileDriverRig *rig, u32 palette)
{
    rig->main.position = rig->position;
    rig->main.position.x += 44;
    rig->main.position.y += 64;
    rig->main.position.z += 44;
    if (rig->state == 8) {
        s32 offset;
        offset = (ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) & 15) - 8;
        rig->main.position.x += offset;
        rig->main.position.z -= offset;
    }
    PlayerCue_StepSequence((struct ContactSwarmSprite *)&rig->main, &rig->main.sequence);
    AnimData_SelectPaletteBank(rig->main.graphics, palette);
    PileDriverRig_TickPrimarySprites(rig, palette);
    PileDriverRig_TickSecondarySprites(rig, palette);
}

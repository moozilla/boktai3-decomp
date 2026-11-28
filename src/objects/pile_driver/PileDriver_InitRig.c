#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig_setup.h"

void PileDriver_InitRig(struct PileDriver *panel)
{
    struct PileDriverRig *rig = &panel->rig;
    s32 rate;
    const u16 *table;
    s32 power;
    rig->origin = panel->center;
    rig->origin.x -= 32;
    rig->origin.z -= 32;
    rig->position = rig->origin;
    rig->position.y += 128;
    Mod(ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR), 600);
    gRandomIndex = (gRandomIndex + 1) & 1023;
    PileDriverRig_InitSprites(rig);
    if (Script_SeekToKeyword('L'))
        power = Script_GetValue();
    else
        power = 5;
    PileDriverRig_InitCollider(rig, power);
    PileDriverRig_SetState(rig, 0);
    rig->angle = 160;
    rig->turnStep = 0;
    table = gRandomTable;
    rate = (ParticleRandom_ReadDirectSample(table) & 15) + 8;
    rig->turnRate = rate;
    if (ParticleRandom_ReadDirectSample(table) & 1)
        rig->turnRate = -rate;
    rig->turnDuration = (ParticleRandom_ReadDirectSample(table) & 63) + 192;
    rig->motionFlag = 0;
    rig->distance = 0;
    rig->speed = (u8)ParticleRandom_ReadDirectSample(table) + 192;
    rig->verticalStep = (ParticleRandom_ReadSample(table) & 63) + 64;
    rig->selectionTimer = 600;
    PileDriverRig_InitPayloadVectors(rig);
    rig->parent = panel;
}

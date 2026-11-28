#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver_rig.h"
static inline s32 scale12(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}
static inline s32 scale24(s32 value)
{
    return value >= 0 ? value >> 24 : -((-value) >> 24);
}
static inline u32 readWord(const u16 *table, u32 index)
{
    return table[index];
}
#define SCALE12(out, n)                                                                            \
    do {                                                                                           \
        (out) = scale12(n);                                                                        \
    } while (0)
void PileDriverRig_TickWandering(struct PileDriverRig *rig)
{
    u32 angle;
    u32 turnStep;
    s32 value;
    s32 wave;
    s32 x;
    s32 z;
    u16 *timer;
    turnStep = (u16)rig->turnStep;
    if (rig->turnStep < rig->turnRate)
        rig->turnStep = turnStep + 1;
    else if (rig->turnStep > rig->turnRate)
        rig->turnStep = turnStep - 1;
    timer = &rig->turnDuration;
    if (--*timer == 0) {

        const u16 *table = gRandomTable;
        s32 step;
        step = (ParticleRandom_ReadSample(table) & 7) + 12;
        rig->turnRate = step;
        if (ParticleRandom_ReadSample(table) & 1)
            rig->turnRate = -step;
        *timer = (ParticleRandom_ReadSample(table) & 63) + 32;
    }
    rig->angle = (rig->angle + 4095 + (u16)rig->turnStep) & 4095;
    angle = rig->angle >> 4;
    timer = &rig->verticalStep;
    if (--*timer == 0) {
        rig->speed = (u8)ParticleRandom_ReadDirectSample(gRandomTable) + 192;
        *timer = (ParticleRandom_ReadDirectSample(gRandomTable) & 63) + 64;
    }
    rig->distance = (rig->distance * 15 + rig->speed) >> 4;
    {
        s32 radius = rig->distance;
        value = gUnk_086149C4[(angle + 64) & 255] * radius;
    }
    SCALE12(x, value);
    wave = gUnk_086149C4[rig->motionFlag];
    value = (gUnk_086149C4[(angle + 64) & 255] << 5) * wave;
    rig->position.x = rig->origin.x + x + scale24(value);
    value = rig->distance * gUnk_086149C4[angle];
    SCALE12(z, value);
    wave = gUnk_086149C4[rig->motionFlag];
    value = (gUnk_086149C4[angle & 255] << 5) * wave;
    rig->position.z = rig->origin.z + z + scale24(value);
    if (rig->selectionTimer <= 2) {
        rig->selectionTimer = 600;
        rig->selectedSubject = PileDriverRig_SelectActiveSubject(rig);
        if (rig->selectedSubject >= 0)
            PileDriverRig_SetState(rig, 4);
    } else
        rig->selectionTimer -= 2;
}

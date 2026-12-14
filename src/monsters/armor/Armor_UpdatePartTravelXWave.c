#include "global.h"
#include "monsters/armor/armor_part_queue.h"
extern s16 gSineTable[];
s32 Div(s32, s32);
void Armor_UpdatePartWaveXReturn(struct ArmorLaunchPart *);
void Armor_UpdatePartTravelXWave(struct ArmorLaunchPart *p)
{
    s32 wave;
    p->rotation += p->spinStep;
    wave = (gSineTable[(u8)p->timer] >> 3) * p->turnDirection;
    p->position.x = p->start.x + Div(p->delta.x * p->timer, 128) + wave;
    p->position.y = p->start.y + Div(p->delta.y * p->timer, 128);
    p->position.z = p->start.z + Div(p->delta.z * p->timer, 128);
    p->timer++;
    if (p->timer > 128)
        p->update = Armor_UpdatePartWaveXReturn;
}

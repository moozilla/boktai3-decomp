#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"

extern s16 gSineTable[];
s32 Div(s32, s32);

void Armor_UpdatePartWaveZReturn(struct ArmorLaunchPart *p)
{
    s32 wave;
    p->rotation += p->spinStep;
    wave = (gSineTable[(0x100 - p->timer) & 0xff] >> 3) * p->turnDirection;
    p->position.x = p->start.x + Div(p->delta.x * p->timer, 128);
    p->position.y = p->start.y + Div(p->delta.y * p->timer, 128);
    p->position.z = p->start.z + Div(p->delta.z * p->timer, 128) + wave;
    if (--p->timer == 0) {
        p->rotation = 0x80;
        ArmorLaunchPart_SetAction(p, 1, ARMOR_PART_ACTION_ORBIT);
    }
}

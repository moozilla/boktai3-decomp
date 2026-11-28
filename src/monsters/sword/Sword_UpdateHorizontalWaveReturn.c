#include "monsters/sword/sword_task.h"
#include "monsters/sword/sword_wave_component.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void IvyChild_UpdateAfterBob(struct SwordComponent *);
void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *p)
{
    s32 wave, position;
    const s16 *table;
    p->sprite.attribute += p->rotationStep;
    table = gUnk_086149C4;
    position = p->timer;
    wave = (table[(256 - position) & 255] >> 3) * p->orbitDirection;
    p->sprite.position.x = p->origin.x + Div(p->delta.x * position, 128) + wave;
    p->sprite.position.y = p->origin.y + Div(p->delta.y * p->timer, 128);
    p->sprite.position.z = p->origin.z + Div(p->delta.z * p->timer, 128);
    p->timer--;
    if (p->timer == 0) {
        p->sprite.attribute = 128;
        SwordWaveComponent_SetAction(p, 1, 1);
        p->update = IvyChild_UpdateAfterBob;
    }
}

#include "global.h"
#include "monsters/sword/sword_task.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *);

void Sword_UpdateHorizontalWaveFlight(struct SwordComponent *component)
{
    s32 wave, position;
    const s16 *table;

    component->sprite.attribute += component->rotationStep;
    table = gUnk_086149C4;
    position = component->timer;
    wave = (table[*(u8 *)&component->timer] >> 3) * component->orbitDirection;
    component->sprite.position.x =
        component->origin.x + Div(component->delta.x * position, 128) + wave;
    component->sprite.position.y =
        component->origin.y + Div(component->delta.y * component->timer, 128);
    component->sprite.position.z =
        component->origin.z + Div(component->delta.z * component->timer, 128);
    component->timer++;
    if (component->timer > 128)
        component->waveUpdate = Sword_UpdateHorizontalWaveReturn;
}

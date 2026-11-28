#include "monsters/sword/sword_task.h"
#include "monsters/sword/sword_wave_component.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void IvyChild_UpdateAfterBob(struct SwordComponent *);
void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *component)
{
    s32 wave, position;
    const s16 *table;
    component->sprite.attribute += component->rotationStep;
    table = gUnk_086149C4;
    position = component->timer;
    wave = (table[(256 - position) & 255] >> 3) * component->orbitDirection;
    component->sprite.position.x =
        component->origin.x + Div(component->delta.x * position, 128) + wave;
    component->sprite.position.y =
        component->origin.y + Div(component->delta.y * component->timer, 128);
    component->sprite.position.z =
        component->origin.z + Div(component->delta.z * component->timer, 128);
    component->timer--;
    if (component->timer == 0) {
        component->sprite.attribute = 128;
        SwordWaveComponent_SetAction((void *)component, 1, 1);
        component->update = IvyChild_UpdateAfterBob;
    }
}

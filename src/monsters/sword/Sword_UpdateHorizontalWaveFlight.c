#include "global.h"
#include "monsters/sword/sword_task.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
void Sword_UpdateHorizontalWaveReturn(struct SwordComponent *);

void Sword_UpdateHorizontalWaveFlight(struct SwordComponent *component)
{
    s32 wave;

    component->sprite.attribute += component->motion.rotationStep;
    wave = (gSineTable[(u8)component->motion.timer] >> 3) * component->motion.orbitDirection;
    component->sprite.position.x = component->motion.origin.x +
                                   Div(component->motion.delta.x * component->motion.timer, 128) +
                                   wave;
    component->sprite.position.y =
        component->motion.origin.y + Div(component->motion.delta.y * component->motion.timer, 128);
    component->sprite.position.z =
        component->motion.origin.z + Div(component->motion.delta.z * component->motion.timer, 128);
    component->motion.timer++;
    if (component->motion.timer > 128)
        component->motion.waveUpdate = Sword_UpdateHorizontalWaveReturn;
}

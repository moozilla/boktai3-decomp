#include "monsters/sword/sword_task.h"
void Sword_InitWaveAttack(struct SwordComponent *);
void Sword_UpdateWaveAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component, 1))
        component->waveUpdate = Sword_InitWaveAttack;
    if (component->waveUpdate)
        Callback_InvokeActor(component, component->waveUpdate);
}

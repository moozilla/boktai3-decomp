#include "monsters/sword/sword_task.h"
void Sword_InitWaveAttack(struct SwordComponent *);
void Sword_UpdateWaveAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component))
        component->motion.waveUpdate = Sword_InitWaveAttack;
    if (component->motion.waveUpdate)
        Callback_InvokeActor(component, component->motion.waveUpdate);
}

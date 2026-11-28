#include "monsters/sword/sword_task.h"
void Sword_InitSpinningLunge(struct SwordComponent *);
void Sword_UpdateSpinningLungeAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component, 1))
        component->lungeUpdate = Sword_InitSpinningLunge;
    if (component->lungeUpdate)
        Callback_InvokeActor(component, component->lungeUpdate);
}

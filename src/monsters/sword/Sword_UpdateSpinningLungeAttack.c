#include "monsters/sword/sword_task.h"
void Sword_InitSpinningLunge(struct SwordComponent *);
void Sword_UpdateSpinningLungeAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component))
        component->motion.lungeUpdate = Sword_InitSpinningLunge;
    if (component->motion.lungeUpdate)
        Callback_InvokeActor(component, component->motion.lungeUpdate);
}

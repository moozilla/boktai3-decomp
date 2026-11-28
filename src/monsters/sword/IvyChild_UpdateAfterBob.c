#include "monsters/sword/sword_task.h"

void Ivy_UpdateChildBobbing(struct SwordComponent *);
void Ivy_BeginChildRandomDelay(struct SwordComponent *);
void IvyChild_UpdateAfterBob(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component, 1))
        component->bobUpdate = Ivy_BeginChildRandomDelay;
    Ivy_UpdateChildBobbing(component);
    if (component->bobUpdate)
        Callback_InvokeActor(component, component->bobUpdate);
}

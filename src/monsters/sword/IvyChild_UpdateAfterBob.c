#include "monsters/sword/sword_task.h"

void Ivy_UpdateChildBobbing(struct SwordComponent *);
void Ivy_BeginChildRandomDelay(struct SwordComponent *);
void IvyChild_UpdateAfterBob(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component))
        component->motion.bobUpdate = Ivy_BeginChildRandomDelay;
    Ivy_UpdateChildBobbing(component);
    if (component->motion.bobUpdate)
        Callback_InvokeActor(component, component->motion.bobUpdate);
}

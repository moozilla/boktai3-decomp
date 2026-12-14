#include "monsters/sword/sword_task.h"

void Sword_UpdateChildBobbing(struct SwordComponent *);
void Sword_BeginChildRandomDelay(struct SwordComponent *);
void Sword_UpdateAfterBob(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component))
        component->motion.bobUpdate = Sword_BeginChildRandomDelay;
    Sword_UpdateChildBobbing(component);
    if (component->motion.bobUpdate)
        Callback_InvokeActor(component, component->motion.bobUpdate);
}

#include "monsters/sword/sword_task.h"
void Sword_BeginTargetOrbit(struct SwordComponent *);
void Sword_UpdateThrustAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component))
        component->motion.thrustUpdate = Sword_BeginTargetOrbit;
    if (component->motion.thrustUpdate)
        Callback_InvokeActor(component, component->motion.thrustUpdate);
}

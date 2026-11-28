#include "monsters/sword/sword_task.h"
void Sword_BeginTargetOrbit(struct SwordComponent *);
void Sword_UpdateThrustAttack(struct SwordComponent *component)
{
    if (SwordComponent_TakeEntry(component, 1))
        component->thrustUpdate = Sword_BeginTargetOrbit;
    if (component->thrustUpdate)
        Callback_InvokeActor(component, component->thrustUpdate);
}

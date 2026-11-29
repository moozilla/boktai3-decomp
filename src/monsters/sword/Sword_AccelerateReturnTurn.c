#include "monsters/sword/sword_task.h"
void IvyChild_UpdateAfterBob(struct SwordComponent *);

void Sword_AccelerateReturnTurn(struct SwordComponent *component)
{
    struct SwordTask *parent = component->parent;
    s32 i;
    for (i = 0; i < component->turnSteps; i++) {
        component->sprite.attribute += (u8)component->orbitDirection;
        if (component->sprite.attribute == 128) {
            SwordComponent_SetAction(component, 1, 1);
            component->update = IvyChild_UpdateAfterBob;
            return;
        }
    }
    if (!(parent->ticks & 7)) {
        if (++component->turnSteps > 6)
            component->turnSteps = 7;
    }
}

#include "monsters/sword/sword_task.h"
void IvyChild_UpdateAfterBob(struct SwordComponent *);

void Sword_AccelerateReturnTurn(struct SwordComponent *component)
{
    struct SwordTask *parent = component->motion.parent;
    s32 i;
    for (i = 0; i < component->motion.turnSteps; i++) {
        component->sprite.attribute += (u8)component->motion.orbitDirection;
        if (component->sprite.attribute == 128) {
            SwordComponent_SetAction(component, 1, 1);
            component->motion.update = IvyChild_UpdateAfterBob;
            return;
        }
    }
    if (!(parent->ticks & 7)) {
        if (++component->motion.turnSteps > 6)
            component->motion.turnSteps = 7;
    }
}
